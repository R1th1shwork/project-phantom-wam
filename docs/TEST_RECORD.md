# Test record

| Test | Kind | Result |
|---|---|---|
| Flights 1 and 2, payload on a borrowed FMS Ranger, data to SD card | Flight | Data recovered. 6 to 7 minutes each, up to 150 m |
| Flights 3 and 4, E-flite Apprentice, own flight software with an MPU-6050 and RadioLink R12F receiver, factory stabiliser off, GPS lock, live NRF24 telemetry, more sensors | Flight | Flown by the founder, with a qualified pilot beside him on a second transmitter, ready to take over. Levelled itself after a jerk. Live data received from every added sensor |
| PM2.5 sensor beside another sensor at the flying club, ground level | Ground | Compared before relying on it in the air. Not yet compared with a certified station |
| Indoor Mercury test, first session | Ground | 25.9 °C, 39%, raw gas 778 to 797. The PM2.5 16 and PM10 27 on the screen may have been estimated by the program |
| Indoor Mercury test, second session | Ground | 26.7 to 26.8 °C, 58%, raw gas 786 |
| ATOMRC Dolphin at power | Ground | Not flown. The first battery was four cells and it needed six. The bigger pack was then too heavy with every sensor on board. Vibration also shook sensor plugs loose during the test at power |
| Flight controller mathematics | Computer | Pass |
| Updated code for the older Arduino Nano design, 28 December 2026 | Computer | Sixteen checks pass on a laptop. Not run on the aircraft, and not flown |
| WAM-1 balance check, 29 November 2026 | Calculation | Static margin about -47%. Not flyable as drawn |
| Vertical take-off mission in Gazebo | Simulation | Landed 0.05 m from the pad centre |
| WAM-1 prints | Print | Tail hub, tail tube and four fins printed. Two fins needed a second attempt |

About 28 minutes of flight data are logged across the four flights. The total flying time counted by the founder is more than 32 minutes; the difference is not logged here.

## Open questions

- The flight graphs were made clearer from noisy raw readings using Mercury Intelligence, an AI tool. They show a shape and not exact values. See `evidence/flight_graphs/README.md`.
- CO₂ rose with height on the charted flight. That is more likely the sensor, or the AI, than the sky.
- Particles fell with height in the first campaign and rose in the later graphs. A comparison beside a certified station comes next.

## Video files

The first flight is in `evidence/videos/flight`. The other folders are ground tests. `evidence/videos/README.md` lists all 28 clips.
