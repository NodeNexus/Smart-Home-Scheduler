# Home scheduler

Two daily periods for one appliance, kept on time by the internet, with a switch for exceptions.

**[Try it in your browser](https://nodenexus.github.io/Smart-Home-Scheduler/)**

[![Home scheduler, shown in its browser demo](https://nodenexus.github.io/Smart-Home-Scheduler/preview.png)](https://nodenexus.github.io/Smart-Home-Scheduler/)

## What it does

- Switches a relay for two periods a day, including ones that run past midnight.
- Gets the time from the internet, so there is no clock module to buy or set.
- Lets you switch by hand. The override ends at the next scheduled change.
- Remembers the periods after a power cut.

## Parts

- ESP32 dev board
- Relay board

## Wiring

| Part | Pin | Board |
|---|---|---|
| Relay | IN | GPIO27 |

Relay board to 5 V and GND.

## Build it

1. Next to `Smart-Home-Scheduler.ino`, copy `secrets.example.h` to `secrets.h` and put your Wi-Fi name and password in it. Git ignores that file.
2. Open `Smart-Home-Scheduler.ino` in the Arduino IDE, choose the board **ESP32 Dev Module** and upload.
3. Open the Serial Monitor at 115200 baud. It prints the address to open on your phone.
4. Set `TIMEZONE` if you are not in India.

Libraries, from the Arduino Library Manager: ArduinoJson 7.4.3.

## Settings

At the top of `Smart-Home-Scheduler.ino`:

| Setting | Default | What it does |
|---|---|---|
| `TIMEZONE` | IST-5:30 | Time zone in POSIX format. |
| `RELAY_ON` | HIGH | Use `LOW` for relay boards that switch on a low signal. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- Nothing is scheduled until the board has reached the internet once. For an offline timer see [HomeApplianceScheduler](https://github.com/NodeNexus/HomeApplianceScheduler).
- Relays that switch mains voltage need an enclosure, a fuse and someone who knows mains wiring.

## Licence

[MIT](LICENSE)
