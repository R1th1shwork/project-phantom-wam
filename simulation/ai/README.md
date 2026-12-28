# AI image detection (inside the VTOL simulation folder)

This is a copy of the detector in `software/ai_detection`: a pre-trained **YOLOv8n** neural
network (80 COCO classes) run with `onnxruntime` on CPU, offline. It detects
objects such as boats, people, cars and birds in a photo and writes an alert
JSON. It is **not** trained on WAM-1 data and does not detect oil sheen or gas
by itself. It has not been run on the simulated flight or on my real flights.

## Run

```
cd simulation/ai
python detect.py --image samples/coast_boat.jpg --out runs_boat
```

Output: `runs_boat/coast_boat_annotated.jpg` (boxes drawn) and
`runs_boat/alerts.json` (every detection with class, confidence and box).

## What is in this folder

| Path | What it is |
|---|---|
| `detect.py` | Letterbox, ONNX inference, decode + class-aware NMS, drawing, alert JSON |
| `models/yolov8n.onnx` | Pre-trained model file (12.8 MB) |
| `samples/` | Test photos: `coast_boat.jpg`, `coast_crop.jpg`, `coast_test.jpg`, `bus.jpg` |
| `runs_boat/`, `runs_coast/` | Saved proof outputs from earlier runs |
| `tests/test_detect.py` | Unit tests for letterbox, IoU, NMS and decode |

## Tests

```
cd simulation/ai
python -m unittest discover -s tests -v
```

Proof numbers for the current copy are in `../docs/PROOF.md`.
