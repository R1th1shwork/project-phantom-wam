# Project Phantom: White Angel

![Frames from the first flight](docs/pictures/first_flight.jpg)

**Small electric aircraft made to read the air, the ground and nature.** The air sensors have flown. The rest is planned.

My name is Rithish Dharanidharan. I am a Class 12 student in Sharjah, United Arab Emirates, and I founded Project Phantom. This page is written by me, for anyone who wants to know what I have built and whether it is real.

> © Rithish Dharanidharan. All rights reserved. Open for checking, not for copying. See [LICENSE](LICENSE).

**New here? Open the [GUIDE](GUIDE.md).** It tells you what to look at first and how to open every file.

| If you have | Open |
|---|---|
| 5 minutes | [The video](evidence/Project-Phantom-demo-video.mp4) or a [smaller copy](evidence/Project-Phantom-demo-video-light.mp4): seven short chapters |
| 10 minutes | [The judge edition](docs/Project-Phantom-judge-version.pdf): 37 pages. Pages 3 to 14 are the short read |
| More time | [The full document](docs/Project-Phantom-White-Angel.pdf): 213 pages, with an index |
| A doubt | [All 28 test videos](evidence/videos), sorted, with a note on each one |

**On this page:** [Why](#why-i-am-doing-this) · [More than the air](#more-than-the-air) · [How it works](#how-it-works) · [My story](#how-it-happened) · [The aircraft](#the-aircraft) · [Sustainability](#sustainability) · [Cost](#what-it-costs-and-what-it-replaces) · [The brain](#the-brain) · [Simulation](#simulation) · [What is true today](#what-is-true-today) · [What went wrong](#what-went-wrong) · [What comes next](#what-comes-next) · [Folders](#folders) · [Run it](#run-it)

---

> **Actively in development.** WAM-2 and WAM-3 are in build now, and this repository keeps changing as the work goes on.

## Why I am doing this

**All of this was possible because of one small thought in my mind: why should protecting our home be a burden? It should not be. That is why I made all of this.**

Data about the air often arrives too late.

A ground station reads one point very well. A satellite reads a whole region, on its own schedule. Between them is a gap, from the ground to a few hundred metres. That is the air people breathe. It is also the air a leak, a fire or a dust source moves through first.

So I put sensors on a plane.

The goal is **one plane for all**: one core that a school, a farm, a city or a coast guard can fit to its own job. It should be cheap enough to own, and simple enough to repair with a printer and a hex key.

Phantom is a mix of an aeroplane and a helicopter: an aircraft meant to take off straight up, and then fly efficiently on its wing. The payload has flown. The vertical take-off is still a simulation.

## More than the air

The ground, the sea, the animals and the plants change too, and most of those changes are seen late.

| What it reads | The question | State today |
|---|---|---|
| **The air** | Dust, gas, CO₂, heat and humidity, at which height? | **Flown**, four times |
| **The ground** | Which pile is warming? What was dumped since last week? | Next: heat module and camera |
| **The sea and coast** | Is there oil, plastic or somebody in trouble? | Next: camera |
| **Animals** | How many, where, and when do they move? Is the migration early or late this year? | Planned |
| **Plants** | Is one species spreading, shrinking or drying out, season after season? | Planned |

**The method is the same for all of them.** Fly the same path, at the same height, again and again, and compare. One flight gives a picture. A year of flights shows a migration, or a mangrove growing back.

**What is still missing.** Only the air sensors have flown. My public detector finds boats, vehicles and people, and it has not been taught any animal or plant species. That needs a camera module, pictures to train on, and an ecologist who can tell me when I am wrong. The aircraft would also stay high enough not to disturb the animals it counts.

## How it works

![From the air to a decision](docs/pictures/d_flow.jpg)

1. **Sensors** sample the air: fine dust, carbon dioxide, gas, temperature, humidity and pressure.
2. **The flight computer** adds a time, a place and a height.
3. **A memory card** keeps everything, even if the radio dies.
4. **The radio** sends a short version down, live.
5. **Mercury**, my ground station, draws it and compares it with a limit.
6. **A person** decides.

Everything on the ground runs on one laptop. Nothing goes to a cloud.

| Sensor | Reads | What it is bad at |
|---|---|---|
| PMS5003 | PM1.0, PM2.5, PM10 | It can read damp air as dust |
| BME680 | Temperature, humidity, pressure, vapours | Warmed by electronics beside it |
| SCD40 or similar | Carbon dioxide | Slow. Needs fresh air calibration |
| MQ-135 | Several gases together | Cannot say which gas |
| GPS | Position, height, time | Height is its weakest number |
| MPU-6050 | Motion | Drifts slowly |

My sensors can make errors. This is a student project, and a reference monitor costs far more. They are good at one question: *is it worse here than there?* They are not good enough for a legal limit, and I do not claim that they are.

## How it happened

![The road to White Angel](docs/pictures/d_line.jpg)

It can look like many projects. It is one. Every prototype answers one question for the same goal.

### 1. A sketch and a box

![The first sketch, and my bench](docs/pictures/ph_sketch.jpg)

It started in a notebook. In December 2025 I learned to solder and joined an Arduino to a dust sensor, a gas sensor, GPS and a radio. It broke three times on the ground. One gas sensor burst on my table. Then it worked, and I made it small enough to hold in one hand.

![The sensor box in my hand](docs/pictures/ph_box.jpg)

[Photographs of the sensors](evidence/photos/sensors)

### 2. The first flight, 18 January 2026

![The Ranger with my payload](docs/pictures/ph_ranger.jpg)

A pilot let me fit my box inside his FMS Ranger. A qualified pilot flew it. I did not. Flights 1 and 2 lasted 6 to 7 minutes each and went up to about 150 m. The data came back on a memory card.

[Watch the first flight](evidence/videos/flight/01-first-flight-18-january-2026.mp4) · [See the graphs](evidence/flight_graphs)

### 3. Data while it happens

A memory card tells you what happened. I wanted to know what was *happening*. So I added a radio link and wrote a ground station.

Flights 3 and 4 were on an E-flite Apprentice. **This time I was on the controls.** The factory stabiliser was switched off. A motion sensor told my software which way was level, and the software helped me hold it there. It kept GPS lock and sent every added sensor down live.

A qualified pilot stood beside me with his own transmitter. If my software had failed, he could have taken full manual control and brought the aircraft down safely.

![Flights 3 and 4](docs/pictures/apprentice_flight.jpg)

Watch: [low pass](evidence/videos/flight/03-flights-3-and-4-apprentice-low-pass.mp4) · [climbing](evidence/videos/flight/04-flights-3-and-4-apprentice-climbing.mp4) · [in the air](evidence/videos/flight/05-flights-3-and-4-apprentice-in-the-air.mp4)

![The Apprentice and the Dolphin at home](docs/pictures/ph_two.jpg)

This is one of my graphs: fine particles against height. The raw readings were noisy, so **I made the graph clearer using Mercury Intelligence**, an AI tool that I made for my ground station. Use it for the shape, not for exact values. [More about the graphs](evidence/flight_graphs/README.md)

![Particles against height](docs/pictures/fl_pm.jpg)

[Live data videos](evidence/videos/live_data). In the cup test I cover the sensors, and the numbers change on the screen.

### 4. The Dolphin

![Ground tests after dark](docs/pictures/v_night.jpg)

I spent months turning an ATOMRC Dolphin into a flying laboratory: autopilot, radio, lights, motor and sensors. Everything on it works on the ground. It has **not flown**. The battery I needed made it too heavy with every sensor on board, and I would rather say that than fly it empty for a photograph.

[Bench videos](evidence/videos/bench) · [Indoor power tests](evidence/videos/indoor)

### 5. The blue parts

I wanted one motor that could steer. I drew a ball joint pushed by two servos and paid a print shop to make it. It tilted. Then it failed. Several versions, all paid for, all weak. So I asked myself why I was not making these.

[Photographs](evidence/photos/thrust_vectoring) · [All 12 designs, in order](cad/thrust_vectoring)

### 6. A printer

Then I won a Creality K2 Plus in a raffle. An idea in the evening could be in my hand in the morning. I taught myself CAD, aerofoils, wing analysis and load checks. One tail fin took **34 versions**. The last change was 0.2 mm.

![Thrust vectoring part, printed by me](docs/pictures/ph_tvc.jpg)

Those nights became the White Angel aircraft.

## The aircraft

WAM means White Angel Mark. White takes in less heat. An angel looks after people from above. And a mark is a promise that there will be another one.

| | WAM-1 | WAM-2 | WAM-3 |
|---|---|---|---|
| | ![WAM-1](docs/pictures/wam1_hero.jpg) | ![WAM-2](docs/pictures/wam2_hero.jpg) | ![WAM-3](docs/pictures/wam3_hero.jpg) |
| **Question** | Can I print my own airframe? | Can I fix balance and add range? | Can I hover on one thrust line? |
| **Type** | Fixed wing, motor at the back, X-tail | Fixed wing, swept, motor at the back | Two motors on one line, tilting |
| **Size** | 997 mm span | 1,280 mm span | 431 mm tall |
| **Weight** | 1.25 to 1.6 kg, estimated | 1.95 kg, calculated | about 1.07 kg, calculated |
| **Battery** | 4S 2500 mAh | 4S 2200 mAh | 4S 2200 mAh |
| **Time in the air** | | 25 to 30 min, calculated | about 6 min, calculated |
| **State** | Tail printed | In build | In build |
| **Flown** | No | No | No |
| **Files** | [CAD](cad/wam1) · [Drawing](blueprints/WAM-1.pdf) | [CAD](cad/wam2) · [Drawing](blueprints/WAM-2.pdf) | [CAD](cad/wam3) · [Drawing](blueprints/WAM-3.pdf) |

**WAM-1 taught me balance.** I checked it before it was finished, and the numbers said no. The balance point was about 100 mm too far back. So I stopped, kept the tail and started again.

**WAM-2 is the correction.** Longer nose, battery far forward, swept wing in five sections. Balance came first this time.

![WAM-2 taken apart](docs/pictures/wam2_explode.jpg)

**WAM-3 is the blue idea, grown up.** Two motors, one above the other, on a mount that tilts about 12 degrees. It is a small machine for learning to balance on a column of air.

**WAM-4 is a concept.** It joins WAM-2 and WAM-3 in one aircraft with its own solar station. A robotic arm catches it above the roof. It is drawn and calculated. Nothing has been built.

| WAM-4 | Its station |
|---|---|
| ![WAM-4 concept](docs/pictures/w4_hero.jpg) | ![Station concept](docs/pictures/st_catch.jpg) |

The final aircraft will not be 3D printed. Printing is for prototypes. The plan is fibreglass and carbon fibre with a honeycomb core, in sections, so that one damaged part is replaced and not the whole wing.

## Sustainability

A machine for the environment should not harm it, so every choice has to waste less.

| Stage | What I do |
|---|---|
| **Flying** | Electric. No fuel is burned in the air |
| **Material** | PLA, a plastic made from plants, at 5 percent infill. One fin is 54 g |
| **Repair** | Screws before glue. Replace one part, and keep the rest |
| **Second life** | Motors, servos, radio and sensors move to the next prototype |
| **End** | Plastic sorted. Batteries and electronics to proper collection |

A kilometre of flight should cost about **0.5 g of CO₂**, calculated. A diesel pickup gives off about 320 g. The larger gain is in what the aircraft finds: a waste pile that is warming, a leak or a dust source, **while it is still small**.

What is still hard: the planned composites are harder to recycle than printed plastic. My answer is small sections, so that less is thrown away, and less often.

## What it costs, and what it replaces

**A whole flight day with Phantom should cost less than a single helicopter hour.** Prices seen on 28 December 2026, at 3.6725 dirhams to the dollar.

| Way of looking | What it costs | Where the number comes from |
|---|---|---|
| **Helicopter with a crew** | About AED 3,700 to 9,800 for **one flight hour** | [Thunder Said Energy](https://thundersaidenergy.com/?p=72344), about USD 1,000 an hour to run a Bell 407. [IBISWorld](https://www.ibisworld.com/united-states/procurement/helicopter-charter-services/52871137/), USD 2,680 an hour to charter in 2026 |
| **Hired drone crew, UAE** | AED 2,000 to 8,000 for **one day** | [SmartQHSE](https://www.smartqhse.com/safety-blog/drone-inspection-construction-uae) |
| **Phantom, full service** | About **AED 2,060 for one flight day**, with pilot, permits and insurance | My calculation, below |
| **Phantom, aircraft only** | About **AED 50 for one flight hour** | My estimate, below |

One year of 48 flight days costs about AED 82,400 to run: crew and travel, permits, insurance, spares and software. That is AED 1,717 a day. The AED 50,000 price, shared over three years, adds AED 347. Together that is about **AED 2,060 a day**.

**The aircraft itself is much cheaper than that: about AED 50 for each flight hour.** I print most of it, so a flight hour costs power, battery wear, wear on the airframe, and repairs. The pilot, the permits and the insurance are the expensive part of the day.

| One flight hour, aircraft only | AED | How I got it |
|---|---|---|
| Electricity | under 1 | About 66 Wh for an hour, calculated |
| Battery wear | about 3 | A pack at AED 250, 200 charges, a little over two charges an hour |
| Aircraft wear | 30 | WAM-2 at AED 4,500, shared over 150 flight hours |
| Propellers, printed parts, repairs | 15 | My allowance |
| **Together** | **about 50** | An estimate. The aircraft has not flown yet |

If the aircraft lasts 100 hours the answer is about AED 64. If it lasts 300 hours it is about AED 34. I will replace this estimate with a measured number after the first season.

| Buying a system that reads the air | AED | Source |
|---|---|---|
| DJI Matrice 350 RTK, no battery or charger | 23,200 | [AMT, Dubai](https://amt.tv/dji-matrice-350-rtk-drone.html) |
| Two TB65 batteries, 3,200 each | 6,400 | [AeroSmart, Dubai](https://store.aerosmart.ae/product/dji-matrice-350-rtk-5-3) |
| BS65 charging station | 4,950 | [AeroSmart, Dubai](https://store.aerosmart.ae/product/dji-matrice-350-rtk-5-3) |
| Sniffer4D Mini2 air sensor, USD 8,960 | about 32,900 | [Blue Skies Drone Shop](https://blueskiesdroneshop.com/products/sniffer4d-mini2), price in the page data, quote needed |
| **Imported drone, ready to read the air** | **about 67,450** | Before shipping of the sensor, tax and training |
| **Phantom, complete system** | **50,000** | My target price, about 26 percent less |

| When something breaks | Imported drone | Phantom |
|---|---|---|
| **What you do** | Register the case and [send it back](https://enterprise.dji.com/fr/djicare-enterprise) | Print the part where you are |
| **How long** | About five working days after they receive it, plus shipping | The next morning |
| **Cost of a small part** | A service plan, or the repair fee | One 54 g fin is about AED 11 of plastic, at [AED 197 a kilo](https://ae.pricena.com/en/product/3d-printer-filament-pla-1kg-for-3d-printing-1-75mm-3d-printer-monkx-color-pla-gn-1kg-price-in-dubai-uae-140864472) |

A small helicopter gives off about [322 kg of CO₂ equivalent an hour](https://www.climatiq.io/data/emission-factor/54ca9be1-dbc0-4c84-8e28-9fc2156721a6). WAM-2 should fly for an hour on about 0.03 kg, calculated. The helicopter figure covers fuel only.

**Where this is not fair to the others**

- A helicopter covers far more ground in an hour, and it can carry people. For a coast of thousands of square kilometres it is still the right tool.
- The helicopter prices are from the United States. I found no published UAE price for one.
- The Phantom numbers are targets and calculations. My own aircraft has not flown yet.
- The DJI system exists today and is proven. If a site needs only photographs, it is cheaper than mine.

## The brain

![Phantom V-1 flight controller](docs/pictures/ph_fc.jpg)

**Phantom V-1** is my own flight controller, drawn in KiCad around a Teensy 4.1. It replaces a nest of loose wires with one board. It is designed and has a second version. It has not been manufactured, because the money ran out. [Files](electronics)

**Mercury** is my ground station. It shows live tiles, charts and alerts on one laptop. The version here runs on sample data, so anyone can try it. [Code](software/mercury_dashboard)

![Mercury with sample data](docs/pictures/ph_dash.jpg)

**The AI detector** finds boats, people and vehicles in photographs, offline. It uses a model that others trained (YOLOv8n). It is tested on sample photographs, not on my flights. [Code](software/ai_detection)

**Another model, not here yet.** I also have another AI model, which I am not uploading yet. I made it to find illegal dumping, oil on water and people who need rescue at sea. In my application I set waypoints for the aircraft. If something moves or changes along that route, the application is made to raise an alert, so that a person can inform the authority. The camera on the aircraft sends live video to my computer, and all the AI runs there, with no cloud. The video link has been tested on the bench and has not flown. Because the model is not public yet, a judge cannot check it, and I do not count it as a tested result.

## Simulation

![A full vertical take-off mission](docs/pictures/c_gz.jpg)

When the airspace closed, I built a sky in a computer. A WAM-1 with a tilting twin rotor stands on its tail, lifts off, leans over, flies on its wing, comes back and lands **0.05 m from the centre of the pad**.

It is a simulation. There is no wind in it, and the vertical take-off kit does not exist as hardware. [Everything about it](simulation) · [The video](simulation/media/videos/wam1_vtol_gazebo_flight.mp4)

## What is true today

Every claim has a label. **Flown** means it happened in the air. **Built** means it exists and works on the ground. **Simulated** and **calculated** mean the numbers come from a computer. **Concept** means it is only drawn.

| What I say | State | Where to check |
|---|---|---|
| Flights 1 and 2: my sensor payload on a borrowed FMS Ranger, up to about 150 m | **Flown** | [First flight](evidence/videos/flight), [graphs](evidence/flight_graphs), [test record](docs/TEST_RECORD.md) |
| Flights 3 and 4: my own flight software on an E-flite Apprentice, with GPS lock and live telemetry | **Flown** | [Flight videos](evidence/videos/flight), [test record](docs/TEST_RECORD.md) |
| Live readings from my sensors | **Built** | [Live data videos](evidence/videos/live_data) |
| Dolphin: autopilot, radio, lights, motor | **Ground tested. Not flown** | [Indoor](evidence/videos/indoor) and [bench](evidence/videos/bench) videos |
| Mercury and the offline AI detector | **Built**, run on sample data | [software](software), tests below |
| Thrust vectoring: 12 designs, printed parts | **Built.** Bench only | [cad/thrust_vectoring](cad/thrust_vectoring), [photos](evidence/photos/thrust_vectoring) |
| Phantom V-1 board | **Designed.** Not manufactured | [electronics](electronics) |
| WAM-1 tail and fins | **Printed.** WAM-1 has not flown | [cad/wam1](cad/wam1) |
| WAM-2 and WAM-3 | **In build.** Not flown | [cad/wam2](cad/wam2), [cad/wam3](cad/wam3), [blueprints](blueprints) |
| Vertical take-off and landing | **Simulated** | [simulation](simulation) |
| WAM-4 and its station | **Concept** | [cad/wam4_station_concept](cad/wam4_station_concept) |

**Why my own aircraft have not flown.** The war in the region closed the airspace, and it stayed closed through the months when I was free. It opened again around November and December, when I was already preparing for my board exams. So the Dolphin and the White Angel aircraft have not flown yet. The Dolphin also had a battery and weight problem. I used that time to test on the computer. The full vertical take-off mission was simulated in Gazebo, and the balance and performance of WAM-2 were calculated.

**What is not here yet.** The raw flight log is not here, and the flight graphs were made clearer using AI. The flight software in [flight_control_bench](software/flight_control_bench) is a bench version and not the one used on those flights. Flights 3 and 4 used a much older design, with an Arduino Nano, four servos, an M10 GPS and an MPU-6050. I no longer use it. [Updated code for that design](software/flight_code_updated) is here, with the [aircraft side of the radio link](software/aircraft_telemetry). Both were tested only on a computer and have not flown. The current version runs on a Teensy 4.1 and is still in development. I will add it here when it is ready. The payload flights carried my electronics on aircraft made by others. My own airframes come next.

## What went wrong

I keep these because they taught me the most.

| What happened | What I changed |
|---|---|
| A power supply spiked and cooked a board | A proper regulator for each part, and a meter before any chip goes in |
| A temperature sensor read 4 to 7 °C wrong and never said so | I compare every sensor with another one |
| A gas sensor burst on the table | A fuse, a current limit, and eye protection every time |
| The Dolphin's battery had four cells and it needed six | I check voltage, current, connector and weight before paying |
| Vibration shook the plugs loose | I designed one board to replace the wires |
| The blue prints failed again and again | I learned to make my own |
| WAM-1 was far too heavy at the back | Balance is now checked first |

## What comes next

| When | What |
|---|---|
| January to March 2027 | Print WAM-2, test the wing with sandbags, weigh and balance it |
| February to May 2027 | WAM-3: bare board test, balance code, tied-down power, tethered hover |
| June 2027 | First flights of my own aircraft, with permission and a qualified pilot |
| After that | The sensors on my own aircraft, then a first site that flies the same path every week |

If a step fails, the next one waits.

## Folders

| Folder | What is inside |
|---|---|
| [`docs/`](docs) | Full document, judge edition, test record, materials |
| [`evidence/`](evidence) | The demo video, 28 test videos, flight graphs, photographs |
| [`cad/`](cad) | 3D models: WAM-1, WAM-2, WAM-3, thrust vectoring, X1300 mounts, WAM-4 station concept |
| [`blueprints/`](blueprints) | Drawings as PDF and JPG |
| [`electronics/`](electronics) | KiCad boards and factory files, versions 1 and 2 |
| [`software/`](software) | Ground station, AI detector, flight control tests, receiver, flight controller firmware |
| [`simulation/`](simulation) | Gazebo world, aircraft model, flight log and video |
| [`analysis/`](analysis) | Balance, flight and cost calculations |

## Run it

You need Python 3.10 or newer.

```bash
pip install -r software/requirements.txt -r simulation/requirements.txt pytest
python -m pytest
python software/mercury_dashboard/server.py --host 127.0.0.1 --port 8765 --source sim
```

The second line runs 41 automated tests. The third starts Mercury with a sample flight. Open http://127.0.0.1:8765 and wait. An alert appears within about 45 seconds. Then unplug your internet. It keeps working.

If something does not run, that is a finding. Please [open an issue](../../issues) and tell me.

## Safety

Flights happen under UAE law, with permission and a qualified pilot. Nothing here has been certified. Keep propellers off for bench work.

## Licence

**All rights reserved. © Rithish Dharanidharan.**

This repository is open for one reason: so that anyone can check the work. You may read it, watch it and run it to verify it. You may not copy it, build it, sell it or use it in your own project without my written permission. See [LICENSE](LICENSE) for the full terms and the few exceptions for earlier MIT files and open-source work by others.

---

*Somebody should look after the air. I would like to help.*
