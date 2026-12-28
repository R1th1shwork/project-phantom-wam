# Thrust vectoring

One motor that can tilt, pushed by two servos, so that the same motor lifts and steers.

![One-piece versions 1 to 4](pictures/one_piece_versions.jpg)

| Stage | Files | What changed |
|---|---|---|
| Blue parts, April and May 2026 | [Photographs](../../evidence/photos/thrust_vectoring) | A ball joint and two small servos. It tilted. The prints were weak and several versions failed |
| Early designs, 2 to 4 November 2026 | `early/01` to `early/08` | Frame, barrel, sleeve, lever plate, then a ball in a socket |
| One piece, 5 November 2026 | `one_piece/` v1 to v4 | Housing and ball print together. v2 is stronger, v3 is cleaner, v4 prints without supports in the ball |

- `.FCStd` files open in FreeCAD, which is free.
- `.stl` files open in any 3D viewer, and GitHub shows them in the browser.
- `one_piece_v4_print.3mf` is the print file for a Creality K2 Plus.
- `source/` holds the scripts that build designs 1 to 3 in FreeCAD.
- The bench test code is in [software/flight_control_bench/tvc_sweep](../../software/flight_control_bench/tvc_sweep).

**State:** printed and moved on the bench. It has not flown.
