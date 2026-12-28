# Guide: how to read this repository

You do not need to know GitHub or write code. Click a link, look, and press Back.

## Choose your path

**I have 5 minutes**
1. Watch [the video](evidence/Project-Phantom-demo-video.mp4). If it does not play on the page, press the download button.
2. Read the table [What is true today](README.md#what-is-true-today).

**I have 15 minutes**
1. Read pages 3 to 13 of [the judge edition](docs/Project-Phantom-judge-version.pdf). The pages after that hold the proof, the bibliography and a glossary.
2. Watch [the first flight](evidence/videos/flight/01-first-flight-18-january-2026.mp4) and [the cup test](evidence/videos/live_data/01-cup-test.mp4).
3. Open one drawing, such as [WAM-2](blueprints/WAM-2.pdf).

**I want to check the engineering**
1. [Test record](docs/TEST_RECORD.md): every test, with the failures.
2. [Electronics](electronics): the KiCad boards.
3. [Analysis](analysis): balance and flight sums.
4. [Simulation](simulation): the Gazebo mission, its log and its limits.
5. Run the tests. The steps are in [Run it](README.md#run-it).

**I want the whole story**

Open [the full document](docs/Project-Phantom-White-Angel.pdf). It has an index, and each part can be read by itself.

| Part | What it covers | Page |
|---|---|---|
| **1. The gap in the sky** | Why the UAE needs eyes between the ground station and the satellite | 12 |
| **2. The idea** | One core, many missions | 26 |
| **3. How it started** | A sketch, two aircraft and four flights | 33 |
| **4. White Angel** | WAM-1, WAM-2 and WAM-3 | 82 |
| **5. The brain** | Sensors, flight controller, Mercury and edge AI | 110 |
| **6. What it is for** | One plane for all: twelve jobs for one core | 136 |
| **7. AED 50,000** | Price, return and the money to get there | 154 |
| **8. Doing it right** | Safety, law, sustainability and the road ahead | 168 |
| **9. The proof** | What is real, what is simulated, and where to check it | 182 |
| **10. The future** | WAM-4, and a home that runs on the sun | 191 |

## What the labels mean

| Label | Meaning |
|---|---|
| **Flown** | It happened in the air, and the data came back |
| **Built** | It exists, and works on the bench or on the ground |
| **Simulated** or **calculated** | The numbers come from a computer |
| **In build** | I am making it now |
| **Concept** | Only drawn and worked out. Nothing is built |

If something has no label, please ask me. Do not assume that it has flown.

## How to open each kind of file

| File | What it is | How to open it |
|---|---|---|
| `.mp4` | Video | Click it. For large ones, press download |
| `.pdf` | Document or drawing | Click it. For large ones, press download |
| `.stl` | 3D model | Click it. GitHub shows it, and you can turn it with the mouse |
| `.FCStd` | 3D design that can be edited | [FreeCAD](https://www.freecad.org), free |
| `.step` | 3D design for any CAD program | FreeCAD, Onshape, Fusion |
| `.3mf` | Print file | Creality Print, or another slicer |
| `.kicad_pcb`, `.kicad_sch` | Circuit board | [KiCad](https://www.kicad.org), free |
| `.ino` | Arduino code | Click it to read it. Arduino IDE to run it |
| `.py` | Python code | Click it to read it |
| `.md` | A page like this one | Click it |
| `.csv` | Table of numbers | Click it, or open it in a spreadsheet |

**To download everything:** go to the main page, press the green **Code** button, then **Download ZIP**. It is about 300 MB.

## Where the videos are

All of them are in [evidence/videos](evidence/videos), with a list that says what each one shows.

| Folder | What you will see |
|---|---|
| [flight](evidence/videos/flight) | The first flight, 18 January 2026, and flights 3 and 4 with me at the controls |
| [live_data](evidence/videos/live_data) | Readings changing on the screen |
| [bench](evidence/videos/bench) | Autopilot, control surfaces, lights and radio |
| [indoor](evidence/videos/indoor) | Motor and propeller power test. Held down, not a flight |
| [printing](evidence/videos/printing) | A thrust vectoring part on my printer |

The sound is removed. My position and private details on screens are blurred.

## Words you may meet

| Word | Meaning |
|---|---|
| **WAM** | White Angel Mark. The family of aircraft I design |
| **Mercury** | My ground station software |
| **Phantom V-1** | My flight controller board |
| **Payload** | The sensors an aircraft carries |
| **Telemetry** | Data sent by radio during a flight or a test |
| **Thrust vectoring** | Steering by tilting the motor |
| **INAV** | Free autopilot software, used on the Dolphin |
| **Gazebo** | Free simulator, used for the vertical take-off mission |
| **PM2.5** | Dust finer than 2.5 thousandths of a millimetre |

## Before you use anything

This is open so that you can check it. It is not open to copy. The terms are in [LICENSE](LICENSE).

If you find a mistake, [open an issue](../../issues). I would like to know.
