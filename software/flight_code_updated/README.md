# Flight code, updated version

**This is a much older design, and I no longer use it.** Flights 3 and 4 used an Arduino Nano, four servos, an M10 GPS and an MPU-6050. This is updated code for that design, rewritten on 28 December 2026. It is not the exact file that flew, and this version has not been flown.

**What comes next.** The current version runs on a Teensy 4.1 and is still in development, so it is not here yet. I will add it to this repository when it is ready. An early draft is in [phantom_v1_fc](../phantom_v1_fc).

My stick and the MPU-6050 share the control, half and half. The GPS gives each reading a place and a height. It does not steer.

| File | What it does |
|---|---|
| `phantom_flight/level_core.h` | The maths: finds the angle, mixes the stick with the sensor, handles a lost radio or a lost sensor |
| `phantom_flight/phantom_flight.ino` | The Arduino part: reads the receiver and the MPU-6050, moves the servos |
| `phantom_flight/gps_nmea.h` | Reads position, height and satellites from the M10 GPS, and drops damaged lines |
| `tests/` | Sixteen checks that run on a laptop |

| If this happens | The code does this |
|---|---|
| Nothing is wrong | Half from the stick, half from the software |
| The motion sensor stops | Stick only |
| The radio is lost for half a second | Ignores the stick and levels the wings |
| The mode switch is down | Stick only |

The throttle never passes through this board. The safety pilot's receiver and its changeover switch come after it, so he can take over at any moment.

**Propeller off** until every surface moves the right way.

**Before any flight**, it still needs: a compile on the real board, a bench test of every direction and failure, a check by a qualified pilot, and permission to fly.

The servo and sensor wiring matches `phantom_fc`. The receiver pins (D2 to D5) and the GPS pin (D0) are set in this version.
