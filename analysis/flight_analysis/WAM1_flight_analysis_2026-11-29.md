# WAM-1: can it fly?

I checked this on 29 November 2026, before the aircraft was finished. Everything here is calculated.

## The answer

The wing makes enough lift, the motor has enough thrust and the tail has enough control. **But the balance point is about 100 mm too far back, so WAM-1 cannot fly as drawn.** The static margin is about -47 percent, and it needs to be above zero.

## Speeds at three weights

Wing area 0.150 m², span 0.996 m, aspect ratio 6.6.

| Weight | Wing loading | Stall speed | Slowest safe speed | Top speed | Best climb |
|---|---|---|---|---|---|
| 1.25 kg | 83 g/dm² | 41 km/h | 53 km/h | 69 km/h | 4.1 m/s |
| 1.37 kg | 91 g/dm² | 43 km/h | 56 km/h | 68 km/h | 3.5 m/s |
| 1.60 kg | 106 g/dm² | 46 km/h | 60 km/h | 68 km/h | 2.6 m/s |

The motor thrust is my estimate, 9.3 N standing still, and it could be 25 percent off.

## Turning, at 1.37 kg and 16 m/s

A 30 degree bank gives a 45 m radius, and 45 degrees gives 26 m. At 60 degrees it stalls. So I would keep the speed above 15 m/s in a turn and the bank under 45 degrees.

## How to fix the balance

| Fix | Static margin | Weight |
|---|---|---|
| Move the wing back about 140 mm | +9% | 1.37 kg |
| Move it about 100 mm and make each fin 27 g | +9.5% | 1.27 kg |
| Add 330 to 660 g in the nose | Balanced | 1.6 to 2.0 kg, too heavy |

I stopped work on the wing after this, finished the tail, and started WAM-2 from the balance point.

## Does the tail fit together?

Checked on the computer with version 29 of the parts.

- The gap between fin and hub is 0.11 to 0.12 mm, and between flap and fin 0.30 mm. Nothing overlaps.
- The flaps move through their full range without touching anything.
- The fins clear the motor.
- The front joint of the hub still had to be tested with a real print.
