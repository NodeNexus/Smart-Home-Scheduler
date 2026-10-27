// Smart-Home-Scheduler.ino: two daily periods, and an override that ends at the next change.
import { hhmm } from '../kit.js';

export default {
  speed: (c) => c.speed,
  longestStep: 5000,
  note: 'Switch the appliance by hand, then let the clock run until the next scheduled change.',
  controls: [
    { type: 'choice', id: 'speed', label: 'Speed of the clock', value: 1800, options: [[1, 'Real time'], [60, '1 minute a second'], [1800, '30 minutes a second']] },
    { type: 'switch', id: 'internet', label: 'Internet time known', value: true },
  ],
  create: () => {
    const now = new Date();
    return { clock: now.getHours() * 3600 + now.getMinutes() * 60 + now.getSeconds(), on: false, scheduled: false, overridden: false, overrideOn: false, periods: [[420, 480], [1080, 1320]] };
  },
  step(s, c, dt) {
    s.clock = (s.clock + dt) % 86400;
    if (c.internet) {
      const wanted = s.periods.some((period) => isActive(period, Math.floor(s.clock / 60)));
      if (wanted !== s.scheduled) s.overridden = false;
      s.scheduled = wanted;
    }
    s.on = s.overridden ? s.overrideOn : s.scheduled;
  },
  get: {
    '/api/state': (s, c) => ({
      on: s.on, override: s.overridden, timeKnown: c.internet, windows: s.periods,
      time: `${hhmm(s.clock / 60)}:${String(Math.floor(s.clock % 60)).padStart(2, '0')}`,
    }),
  },
  post: {
    '/api/window': (s, c, form) => {
      const slot = Number(form.slot), on = Number(form.on), off = Number(form.off);
      if (![0, 1].includes(slot) || !(on >= 0 && on <= 1439) || !(off >= 0 && off <= 1439)) return [400, 'Check the times.'];
      s.periods[slot] = [on, off];
      return 'Saved.';
    },
    '/api/override': (s, c, { state }) => {
      if (state !== 'on' && state !== 'off') return [400, 'Send state=on or state=off.'];
      s.overrideOn = state === 'on';
      s.overridden = s.overrideOn !== s.scheduled;
      return s.overridden ? 'Switched until the next scheduled change.' : 'Following the schedule.';
    },
  },
  outputs: (s) => [['Relay', s.on]],
};

export function isActive([on, off], minute) {
  if (on < off) return minute >= on && minute < off;
  return on > off && (minute >= on || minute < off);
}
