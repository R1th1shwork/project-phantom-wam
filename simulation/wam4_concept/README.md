# WAM-4 and its autonomous station: a concept

A concept in research. Nothing here has been built or tested yet. `sizing.py` still uses the first, smaller station. The current 3D model is in `cad/wam4_station_concept`.

| File | What it is |
|---|---|
| `mission.py` | The rules for when the pair may fly. Run it to see three example days |
| `sizing.py` | Weight, hover power, cruise power, solar flight time, station energy |
| `propeller_model.py` | Cruise power with two propellers, with variable pitch, and with one stopped |
| `tests/` | Seven checks on `mission.py` |
| `pictures/` | Views drawn from the 3D model |

## Rights

The thrust unit and flight method described here (coaxial counter-rotating electric propellers with variable pitch on both, either or both stopped and locked edge-on in flight, on a tail-sitting aircraft that samples air while it climbs and glides) were recorded by Rithish Dharanidharan on 27 December 2026. No patent has been filed.

**This folder and the WAM-4 and station drawings and `cad/wam4_station_concept` are covered by the repository's [licence](../../LICENSE). All rights reserved.**
