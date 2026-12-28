# Project Phantom: White Angel

![Frames from the first flight](docs/pictures/first_flight.jpg)

**Small electric aircraft that read the air.** By Rithish Dharanidharan, Sharjah, United Arab Emirates.

> © Rithish Dharanidharan. All rights reserved. Open for checking, not for copying. See [LICENSE](LICENSE).

A ground station reads one point. A satellite looks from far above. Phantom flies in between and reads the air people breathe.

## Start here

| If you have | Open |
|---|---|
| 5 minutes | [The video](evidence/Project-Phantom-demo-video.mp4), seven short chapters |
| 10 minutes | [The 12-page version](docs/Project-Phantom-judge-version.pdf) |
| More time | [The full document](docs/Project-Phantom-White-Angel.pdf) |

## Check it yourself

| What I say | State | Where to check |
|---|---|---|
| Flights 1 and 2: my sensor payload on a borrowed FMS Ranger, up to about 150 m | **Flown** | [First flight](evidence/videos/flight), [graphs](evidence/flight_graphs), [test record](docs/TEST_RECORD.md) |
| Flights 3 and 4: my own flight software on an E-flite Apprentice, with GPS lock and live telemetry | **Flown** | [Test record](docs/TEST_RECORD.md) |
| Live readings from my sensors | **Built** | [Live data videos](evidence/videos/live_data) |
| Dolphin aircraft: autopilot, radio, lights, motor | **Ground tested. Not flown** | [Indoor](evidence/videos/indoor) and [bench](evidence/videos/bench) videos |
| Mercury ground station and offline AI detector | **Built**, run on sample data | [software](software), tests below |
| Thrust vectoring: 12 design files, printed parts | **Built.** Bench only | [cad/thrust_vectoring](cad/thrust_vectoring), [photos](evidence/photos/thrust_vectoring) |
| Phantom V-1 flight controller board | **Designed.** Not manufactured | [electronics](electronics) |
| WAM-1 tail and fins | **Printed.** WAM-1 has not flown | [cad/wam1](cad/wam1) |
| WAM-2 and WAM-3 | **In build.** Not flown | [cad/wam2](cad/wam2), [cad/wam3](cad/wam3), [blueprints](blueprints) |
| Vertical take-off and landing | **Simulated** in Gazebo | [simulation](simulation) |
| Fibreglass and carbon fibre airframe with honeycomb sections | **Planned** | The full document |
| WAM-4 and its autonomous station | **Concept** | [cad/wam4_station_concept](cad/wam4_station_concept) |

## The road

![Thrust vectoring, version 1 to 4](cad/thrust_vectoring/pictures/one_piece_versions.jpg)

It can look like many projects. It is one. Every prototype answers one question for the same goal: one plane for all, that reads the air and looks after people.

Sensors on a desk, a box that flew, live data, my own parts, my own aircraft.

## Folders

| Folder | What is inside |
|---|---|
| `docs/` | Full document, 12-page version, test record, materials |
| `evidence/` | Every test video, flight graphs, photographs |
| `cad/` | 3D models: WAM-1, WAM-2, WAM-3, thrust vectoring, X1300 mounts, WAM-4 station concept |
| `blueprints/` | Drawings as PDF and JPG |
| `electronics/` | KiCad boards and factory files, versions 1 and 2 |
| `software/` | Ground station, AI detector, flight control tests, receiver, flight controller firmware |
| `simulation/` | Gazebo world, aircraft model, flight log and video |
| `analysis/` | Balance, flight and cost calculations |

## Run it

```bash
pip install -r software/requirements.txt -r simulation/requirements.txt pytest
python -m pytest
python software/mercury_dashboard/server.py --host 127.0.0.1 --port 8765 --source sim
```

Then open http://127.0.0.1:8765. An alert appears within about 45 seconds. No internet is needed.

## Safety

Flights happen under UAE law, with permission and a qualified pilot. Nothing here has been certified. Keep propellers off for bench work.

## Licence

**All rights reserved. © Rithish Dharanidharan.**

This repository is open for one reason: so that anyone can check the work. You may read it, watch it and run it to verify it. You may not copy it, build it, sell it or use it in your own project without my written permission. See [LICENSE](LICENSE) for the full terms and the few exceptions for earlier MIT files and open-source work by others.
