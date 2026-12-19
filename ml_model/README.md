# Edge Impulse ML Model — `team77pcbcupid`

On-device computer vision classifier exported for Arduino / ESP32-S CAM.

## Files
- [`ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip`](ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip) — Full installable Edge Impulse Arduino library (`5.66 MB` compressed, `22.51 MB` / 1,480 files uncompressed).
- [`model_info/`](model_info/) — Extracted header snapshots (`model_metadata.h`, `model_variables.h`, `team77pcbcupid_inferencing.h`) for quick inspection on GitHub without unzipping the SDK.

## Model Metadata (Extracted from `model_metadata.h` & `model_variables.h`)
| Parameter | Value |
|---|---|
| Project Name | `team77pcbcupid` |
| Project ID | `1197323` |
| Project Owner | `rithish4w` |
| Deploy Version | `2` |
| Sensor Type | Camera (`EI_CLASSIFIER_SENSOR_CAMERA`) |
| Input Resolution | `96 × 96` RGB (`EI_CLASSIFIER_NN_INPUT_FRAME_SIZE = 27,648`) |
| Resize Mode | `EI_CLASSIFIER_RESIZE_FIT_SHORTEST` |
| Labels (`3`) | `"ball"`, `"cube"`, `"pyramid"` |
| Inference Engine | TFLite Micro (`EI_CLASSIFIER_TFLITE`) |
| Compilation | EON Compiled (`EI_CLASSIFIER_COMPILED = 1`) |
| Quantization | Int8 (`EI_CLASSIFIER_QUANTIZATION_ENABLED = 1`) |
| Largest Tensor Arena | `256,403 bytes` (~250.4 KB — requires PSRAM on ESP32-CAM) |

## Installation in Arduino IDE
1. Open Arduino IDE → `Sketch` → `Include Library` → `Add .ZIP Library…`
2. Select [`ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip`](ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip).
3. Include `<team77pcbcupid_inferencing.h>` (already configured in [`../firmware/esp32_cam_classifier/esp32_cam_classifier.ino`](../firmware/esp32_cam_classifier/esp32_cam_classifier.ino)).
