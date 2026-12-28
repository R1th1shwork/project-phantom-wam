# The simulated flight

This is a computer simulation of WAM-1 taking off straight up, flying on its wing and landing on its tail. I ran it in Gazebo on 19 December 2026.

**It is a simulation only. The vertical take-off kit does not exist as hardware, and WAM-1 has not flown.**

![WAM-1 on the pad, standing on its tail](media/photos/00_on_pad_tail_sit.jpg)

## Watch it

| File | What it shows |
|---|---|
| [Flight video](media/videos/wam1_vtol_gazebo_flight.mp4) | The whole flight, 70 seconds, with live numbers on the picture |
| [Photographs](media/photos) | Nine moments, from standing on the pad to landing |
| [Flight profile](media/photos/flight_profile_gazebo.png) | Height, speed, tilt and thrust through the flight |
| [Map](media/photos/mission_map_gazebo.png) | The track from above |
| [Flight log](media/gz_run.csv) | 1,404 rows, 20 a second. This is the simulator's own log |

## What happened in the flight

| Part of the flight | Time | What the aircraft did |
|---|---|---|
| On the pad | 0 to 1 s | Stood on its tail |
| Take-off | 1 to 11 s | Climbed straight up to 20 m at 2 m/s |
| Hover | 11 to 13 s | Held still at 20 m |
| Leaning over | 13 to 22 s | The wing took the weight. Speed rose to 16 m/s |
| Cruise | 22 to 43 s | Flew the route on its wing, at 16.8 m/s and 20 to 27 m high |
| Leaning back | 43 to 51 s | Slowed down and stood up again |
| Landing | 51 to 66 s | Came straight down and touched **0.05 m from the centre of the pad** |

Hovering needed about 14.5 N of thrust. Cruise needed about 1.6 N. That is why I want an aircraft that hovers for seconds and flies on its wing for the rest.

## How it works

- The aircraft is my WAM-1, version 38, with two rotors on a tilting mount at the tail. The rotors and the mount are only in the simulation.
- Ten joints really move: four tail flaps, two wing surfaces, two for the tilting mount, and the two rotors.
- Gazebo handles gravity, movement and contact with the ground. My Python code works out the lift, drag and thrust, and controls the flight.
- The same control code also runs in a second, simpler program without Gazebo. Both land within 6 cm of the centre.

## What it leaves out

- There is no wind, no ground effect and no airflow from the rotors over the tail.
- The weight of the kit (0.26 kg) and the rotor thrust are my guesses. A real kit could be heavier.
- The thrust is calculated in Python. Gazebo does not simulate the propellers.
- This is not flight code. It has only run on a computer.
- **The lean back is rough.** For about a second the tail flaps swing from one limit to the other, and the aircraft climbs about 9 m while it slows down. It still lands, but this part needs more work.

## Folders

| Folder | What is inside |
|---|---|
| `gazebo/` | The world and the aircraft model. See [its README](gazebo/README.md) |
| `tools/` | The control code, both simulators, and the programs that draw the plots and the video |
| `tests/` | Fourteen checks on the maths and the control code |
| `media/` | Video, photographs, plots and logs |
| `docs/` | [The full report](docs/VTOL_SIM_REPORT.md) and [the commands with their results](docs/PROOF.md) |
| `ai/` | The boat and person detector. See [its README](ai/README.md) |
| `wam4_concept/` | The rules and sums for WAM-4, which is a concept |

## Run it

From the top folder of the repository:

```bash
# The simple version. It needs only Python and numpy
python simulation/tools/sim_local.py --out local_run.csv

# The checks
python -m pytest simulation/tests

# The Gazebo version. It needs pixi, from pixi.sh
cd simulation/gazebo
pixi install
pixi run python ../tools/gz_run.py --out ../media/gz_run.csv --frames ../media/frames
```

## What comes next

1. Weigh real parts, and use the real weight.
2. Make the lean back smooth.
3. Add wind and ground effect.
4. Try the control code on WAM-3, on a tether, before any aircraft with wings.
