# Flight code, updated version

**Written on 28 December 2026. This is not the file that flew on flights 3 and 4, and this version has not been flown.** It is a clean version of the same idea: my stick and the MPU-6050 share the control, half and half.

| File | What it does |
|---|---|
| `phantom_flight/level_core.h` | The maths: finds the angle, mixes the stick with the sensor, handles a lost radio or a lost sensor |
| `phantom_flight/phantom_flight.ino` | The Arduino part: reads the receiver and the MPU-6050, moves the servos |
| `tests/` | Eleven checks that run on a laptop |

| If this happens | The code does this |
|---|---|
| Nothing is wrong | Half from the stick, half from the software |
| The motion sensor stops | Stick only |
| The radio is lost for half a second | Ignores the stick and levels the wings |
| The mode switch is down | Stick only |

The throttle never passes through this board. The safety pilot's receiver and its changeover switch come after it, so he can take over at any moment.

**Propeller off** until every surface moves the right way.

**Before any flight**, it still needs: a compile on the real board, a bench test of every direction and failure, a check by a qualified pilot, and permission to fly.

The servo and sensor wiring matches `phantom_fc`. The receiver pins (D2 to D5) are new in this version.
