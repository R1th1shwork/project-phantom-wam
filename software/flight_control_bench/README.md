# Flight control on the bench

Arduino code for testing control surfaces on the ground. **Propeller off, always.**

| Sketch | What it does |
|---|---|
| `mpu_test` | Checks that the MPU-6050 motion sensor is alive and reads tilt |
| `servo_demo` | Moves each control surface softly, one at a time |
| `sweep_test` | Type an angle, and the surface moves to it. Used to find safe limits |
| `phantom_fc` | The surfaces follow the tilt of the MPU-6050, 250 times a second, with limits, damping and a dead band |
| `tvc_sweep` | Centres the thrust vectoring mount, then sweeps it slowly |

`phantom_fc` here is a bench version from October 2026. It has no radio input, so it is not a complete flight controller and it is not the software described for flights 3 and 4.

For radio input, a failsafe and tests, see the [updated levelling code](../flight_code_updated).
