# Engineering Development Plan & Task Breakdown — EYEON

> **Note:** This document is an **engineering task breakdown generated from the uploaded hardware, CAD, ML, and firmware files** to document the implementation workflow clearly. It is **NOT** an exported CraftifAI FirmGen chat transcript or screenshot. Please add your genuine FirmGen chat export and task-list screenshots into [`../media/firmgen/`](../media/firmgen/) before final submission.

## Phase 1 — System Definition & Architecture
- [x] Define problem: eliminate manual sorting, counting, and batch-limit errors in benchtop packaging lines.
- [x] Split responsibilities across two MCUs:
  - **MCU 1 (ESP32-S CAM):** On-device Edge AI shape classification.
  - **MCU 2 (38-pin ESP32 on BRAMHASTRA):** Motion control, counting, batch limits, alerts, and Wi-Fi web UI.
- [x] Select 3 geometric sorting classes matching the dataset and 3-cup rotary sorter: `ball`, `cube`, `pyramid`.

## Phase 2 — Vision Dataset & Edge Impulse Training
- [x] Capture `296` real `240×240` JPEG images on the conveyor background (`85` ball, `131` cube, `80` pyramid).
- [x] Train & deploy Edge Impulse project **`team77pcbcupid`** (ID `1197323`, v2) with `96×96` RGB input, EON-compiled int8 TFLite Micro (`256,403 B` arena).
- [x] Export Arduino inference library (`ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip`).

## Phase 3 — Custom PCB (`BRAMHASTRA`) & Mechanical Fabrication
- [x] Design 2-layer KiCad 10 carrier PCB (`105.1 × 75.1 mm`, female sockets for ESP32-38P & A4988, Phoenix `+5V`/`+12V` terminals, `J6` I2C, `J11–J13` UART with flash jumpers, `R1` 220 Ω LED driver, buzzer socket, LionCircuits branding).
- [x] Export full Gerber set, drill file, and `.gbrjob` (`pcb/gerbers/`).
- [x] Generate 22 laser-cut DXF conveyor/tri-arm profiles and 12 individual STLs + combined `232×232 mm` print bed STL (`cad/`).

## Phase 4 — Dual-MCU Firmware Implementation
- [x] Implement `firmware/esp32_cam_classifier/esp32_cam_classifier.ino`:
  - Camera capture at `240×240` JPEG → RGB888 resize to `96×96`
  - Edge Impulse `run_classifier()` inference loop
  - Confidence gating (`0.70`), consecutive-frame voting (`2`), cooldown (`1800 ms`)
  - Checksummed 3-byte I2C packet (`0x42`) + optional UART2 ASCII mode
- [x] Implement `firmware/esp32_controller/esp32_controller.ino`:
  - Verified BRAMHASTRA pin map (`GPIO25/26/27` A4988, `GPIO21/22` I2C, `GPIO16/17` UART2, `GPIO32` LED, `GPIO23` buzzer)
  - Shortest-path 3-bucket NEMA 17 positioning (`0°`, `120°`, `240°`) with accel/decel ramp
  - Persistent per-shape counters & limits via ESP32 `Preferences` (NVS)
  - Non-blocking LED + buzzer alert state machine when a limit is hit
  - Embedded responsive Web Dashboard + REST JSON API (`/api/status`, `/api/limits`, `/api/reset`, `/api/silence`, `/api/sort`)

## Phase 5 — Benchtop Integration & Verification (On Hardware)
- [ ] Verify A4988 `Vref` before attaching NEMA 17 coils on `J5`.
- [ ] Test tri-arm alignment at `0°` (`ball`), `120°` (`cube`), and `240°` (`pyramid`) using `/api/sort?id=0|1|2`.
- [ ] Verify live conveyor inference accuracy & tune `CONFIDENCE_THRESHOLD` and `DISPATCH_COOLDOWN_MS`.
- [ ] Confirm buzzer + LED trigger accurately when a shape reaches its configured batch limit (e.g., `10`).
- [ ] Record 1–2 min demo video, capture 4–6 photos (including team group photo), and upload real FirmGen deliverables.
