# EYEON — Automated Two-MCU Vision Sorting & Batch-Limiting System

> **Hardware Hackathon 4.0 Submission** · Custom Carrier PCB: **BRAMHASTRA (ESP32-38P)** · Edge AI Project: **team77pcbcupid**

EYEON is a benchtop automated sorting and batch-quantity control system designed to eliminate manual counting, mis-sorting, and over-packing errors in small-to-medium manufacturing packaging lines. Items move along a laser-cut conveyor past an **ESP32-S CAM (MCU 1)** running an on-device **Edge Impulse** image classifier (`ball`, `cube`, `pyramid`), which sends classification results over **I2C** (or backup **UART2**) to a **38-pin ESP32 (MCU 2)** mounted on the custom **BRAMHASTRA** carrier PCB. MCU 2 rotates a **NEMA 17 stepper** (via an **A4988** driver) to align a 3-cup tri-arm sorter, tracks per-shape counts on a live **Wi-Fi Web Dashboard** with configurable per-shape batch limits (e.g., cap `ball` at 10), and triggers an **LED + buzzer alert** as soon as a target quantity is reached.

![EYEON System Architecture](docs/architecture_diagram.svg)

---

## Table of Contents
- [Problem Statement](#problem-statement)
- [Target Users](#target-users)
- [Key Features](#key-features)
- [System Architecture](#system-architecture)
- [Hardware, PCB & Pinout Summary](#hardware-pcb--pinout-summary)
- [Mechanical & CAD Deliverables](#mechanical--cad-deliverables)
- [Machine Learning & Dataset](#machine-learning--dataset)
- [Firmware & Web Dashboard](#firmware--web-dashboard)
- [Build, Fabrication & Setup Steps](#build-fabrication--setup-steps)
- [Current Limitations & Future Work](#current-limitations--future-work)
- [Repository Structure](#repository-structure)
- [Pre-Submission Checklist](#pre-submission-checklist)

---

## Problem Statement
Small-batch manufacturing, hardware kitting, and electronics packaging lines still rely heavily on manual inspection to sort parts and count batch quantities. Manual sorting causes:
- **Mis-sorted components** entering the wrong bin or customer kit.
- **Batch-limit errors** (over-packing or under-packing containers).
- **Operator fatigue & low throughput** during repetitive counting tasks.
- **Lack of real-time visibility** for supervisors tracking batch completion.

EYEON automates classification, physical routing, live counting, and batch-cap enforcement in a low-cost, modular dual-MCU benchtop footprint.

## Target Users
- **Small & medium manufacturing units (SMMs)** packing uniform geometric components, hardware kits, or molded parts.
- **Robotics / electronics labs & makerspaces** sorting fasteners, enclosures, and demonstration parts.
- **Educational institutions** teaching embedded vision (TinyML), custom PCB design, and closed-loop mechatronics.

## Key Features
- **On-Device Edge AI Vision (MCU 1):** ESP32-S CAM runs an EON-compiled int8 TFLite Micro model (`96×96` RGB input) classifying **`ball`**, **`cube`**, and **`pyramid`** locally with zero cloud dependency.
- **Custom Female-Socket Carrier PCB (`BRAMHASTRA`):** 2-layer `105.1 × 75.1 mm` FR4 KiCad 10 PCB with pluggable female headers for the 38-pin ESP32, A4988 driver, I2C/UART camera links, buzzer, LED, and dual Phoenix screw terminals (`+5V` logic / `+12V` motor).
- **Dual Inter-MCU Links:** Primary **I2C** (`J6`, `GPIO21`/`GPIO22`) plus routed **UART2** (`J11` with flashing isolation jumpers `J12`/`J13`, silkscreened `PULL J12/J13 TO FLASH`).
- **3-Bucket Rotary Sorting:** NEMA 17 stepper + A4988 drives a laser-cut & 3D-printed tri-arm holder (`0°` Ball, `120°` Cube, `240°` Pyramid) with shortest-path stepping and gentle acceleration ramping.
- **Web Dashboard & Batch Limits:** Embedded HTTP dashboard hosted directly on MCU 2 with live counters, configurable per-shape batch limits (saved in ESP32 NVS), manual test triggers, silence button, and JSON REST API (`/api/status`, `/api/limits`, `/api/reset`, `/api/silence`, `/api/sort`).
- **Audio-Visual Alerts:** Instant LED (`GPIO32` via `R1` 220Ω → `J7`) and buzzer (`GPIO23` → `J8`) alerts when any shape reaches its configured batch cap.

## System Architecture

```mermaid
flowchart LR
    A["Conveyor Belt (DXF + STL)"] --> B["MCU 1: ESP32-S CAM<br/>Edge Impulse (96x96 RGB)"]
    B -- "I2C (J6: IO21/IO22)<br/>or UART2 (J11: IO16/IO17)" --> C["MCU 2: ESP32 38-Pin<br/>on BRAMHASTRA PCB"]
    C -- "STEP/DIR/EN<br/>(IO25/26/27)" --> D["A4988 Driver<br/>(RST bridged to SLP)"]
    D -- "1A 1B 2A 2B (J5)" --> E["NEMA 17 Stepper<br/>3-Cup Tri-Arm Sorter"]
    C -- "IO32 -> R1 220R (J7)" --> F["Status / Alert LED"]
    C -- "IO23 (J8)" --> G["Alert Buzzer"]
    C <--> H["Wi-Fi Web Dashboard<br/>Live Counts & Batch Limits"]
```

## Hardware, PCB & Pinout Summary
The custom carrier board **[`pcb/bramahastra.kicad_pcb`](pcb/bramahastra.kicad_pcb)** was designed in **KiCad 10** (`105.1 × 75.1 mm`, 2-layer FR4 `1.6 mm`, `0.3 mm` min trace / `0.254 mm` clearance, 69 routed copper tracks, LionCircuits logo, 4× M3 mounting holes).

![BRAMHASTRA PCB Preview](pcb/pcb_preview.svg)

| Signal | ESP32 38P Pin | PCB Connector | Destination |
|---|---|---|---|
| `LED_SIG` | `GPIO32` (`J1` Pin 7) | `J7` (via `R1` 220Ω) | Status / Alert LED |
| `STEP_STEP` | `GPIO25` (`J1` Pin 9) | `J3` Pin 7 | A4988 `STEP` |
| `STEP_DIR` | `GPIO26` (`J1` Pin 10) | `J3` Pin 8 | A4988 `DIR` |
| `STEP_EN` | `GPIO27` (`J1` Pin 11) | `J3` Pin 1 | A4988 `EN` (active LOW) |
| `ESP_RX2` | `GPIO16` (`J2` Pin 8) | `J13` → `J11` Pin 2 | ESP32-CAM `U0T` (optional UART) |
| `ESP_TX2` | `GPIO17` (`J2` Pin 9) | `J12` → `J11` Pin 3 | ESP32-CAM `U0R` (optional UART) |
| `I2C_SDA` | `GPIO21` (`J2` Pin 14) | `J6` Pin 4 | ESP32-CAM I2C SDA |
| `I2C_SCL` | `GPIO22` (`J2` Pin 17) | `J6` Pin 3 | ESP32-CAM I2C SCL |
| `BUZZ_SIG` | `GPIO23` (`J2` Pin 18) | `J8` Pin 1 | Active Buzzer `+` |

**Quick links:**
- [PCB Source (`bramahastra.kicad_pcb`)](pcb/bramahastra.kicad_pcb)
- [Gerber Files & Drill (`pcb/gerbers/`)](pcb/gerbers/) · [Gerbers ZIP](pcb/bramahastra_gerbers.zip)
- [Full PCB Documentation](pcb/README.md) · [Complete BOM (`docs/BOM.md`)](docs/BOM.md) · [Detailed Wiring Guide (`docs/WIRING.md`)](docs/WIRING.md)

## Mechanical & CAD Deliverables
The conveyor belt frame, camera stand, background board, and 3-cup rotary sorter are provided as ready-to-manufacture **22 laser-cut DXF files** and **12 individual + 1 combined 3D-print STL files** (`232 × 232 × 53 mm` combined print bed, 9,462 triangles).

![CAD Preview](cad/cad_preview.svg)

- [All DXF Laser-Cut Files (`cad/laser_cut_DXF/`)](cad/laser_cut_DXF/)
- [All 3D-Print STLs (`cad/3D_print_STL/`)](cad/3D_print_STL/)
- [Combined Print Bed STL (`all_3D_print_parts_even_v2.stl`)](cad/all_3D_print_parts_even_v2.stl)
- [Original Mechanical Archive (`cvbelt_laser_and_print_parts.zip`)](cad/cvbelt_laser_and_print_parts.zip)
- [Full CAD & Assembly Documentation](cad/README.md)

## Machine Learning & Dataset
- **Edge Impulse Project:** `team77pcbcupid` (Project ID `1197323`, owner `rithish4w`, Deploy v2)
- **Model Input:** `96 × 96` RGB image (`27,648` features), `EON Compiled Int8 TFLite Micro`, `256,403 B` largest tensor arena
- **Classes:** `ball`, `cube`, `pyramid`
- **Dataset (296 real `240×240` JPEG images):**
  - [`dataset/ball/`](dataset/ball/) — 85 images (`298.0 KB`)
  - [`dataset/cube/`](dataset/cube/) — 131 images (`324.8 KB`)
  - [`dataset/pyramid/`](dataset/pyramid/) — 80 images (`202.2 KB`)
- **Arduino Library:** [`ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip`](ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip) · [ML Model Docs](ml_model/README.md)

## Firmware & Web Dashboard
- **MCU 1 (ESP32-S CAM Classifier):** [`firmware/esp32_cam_classifier/esp32_cam_classifier.ino`](firmware/esp32_cam_classifier/esp32_cam_classifier.ino)
- **MCU 2 (BRAMHASTRA Controller & Web Dashboard):** [`firmware/esp32_controller/esp32_controller.ino`](firmware/esp32_controller/esp32_controller.ino)
- **Firmware Docs & API Reference:** [`firmware/README.md`](firmware/README.md)
- **Engineering Task Plan:** [`docs/DEVELOPMENT_PLAN.md`](docs/DEVELOPMENT_PLAN.md) *(derived from repo artifacts — see checklist below for real FirmGen exports)*

## Build, Fabrication & Setup Steps
1. **Fabricate PCB:** Upload [`pcb/bramahastra_gerbers.zip`](pcb/bramahastra_gerbers.zip) to your fab (LionCircuits / JLCPCB / PCBWay). Specs: 2-layer, `1.6 mm` FR4, `105.1 × 75.1 mm`, `1 oz` copper.
2. **Solder Components:** Populate female sockets `J1`/`J2` (ESP32-38P), `J3`/`J4` (A4988), `J6` (I2C), `J7` (LED), `J8` (Buzzer), `J11` (CAM UART), pin headers `J5`, `J12`, `J13`, resistor `R1` (`220 Ω`), and Phoenix terminals `J9` (`+12V`) & `J10` (`+5V`).
3. **Laser-Cut & 3D-Print Mechanics:** Cut the 22 DXFs from [`cad/laser_cut_DXF/`](cad/laser_cut_DXF/) and print [`cad/all_3D_print_parts_even_v2.stl`](cad/all_3D_print_parts_even_v2.stl) (or individual STLs). Assemble rollers, conveyor bed, camera stand, background board, and 3-cup tri-arm holder on the NEMA 17 shaft.
4. **Set A4988 Current Limit (`Vref`):** Adjust the A4988 potentiometer **before** connecting the NEMA 17 coils to `J5` (`1A 1B 2A 2B`).
5. **Install ML Library & Flash Firmware:**
   - Install [`ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip`](ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip) in Arduino IDE (`Sketch → Include Library → Add .ZIP Library`).
   - **Pull jumpers `J12` & `J13`** before flashing if ESP32-CAM is wired to `J11`.
   - Flash `firmware/esp32_cam_classifier/esp32_cam_classifier.ino` to the **AI-Thinker ESP32-CAM** (PSRAM enabled).
   - Flash `firmware/esp32_controller/esp32_controller.ino` to the **38-pin ESP32 DevKit**.
6. **Power Up & Open Dashboard:** Connect `+5V` to `J10` and `+12V` to `J9` (common GND). Join Wi-Fi AP **`EYEON-Sorter`** (password `eyeon1234`) and browse to `http://192.168.4.1`.

## Current Limitations & Future Work
- **Lighting & Background Sensitivity:** The `96×96` RGB classifier was trained on `240×240` images against a fixed background (`cvbelt_bg_board.dxf`); harsh shadows or glossy reflections may reduce confidence. *Future:* add diffused LED ring lighting and expand dataset augmentation.
- **No Dedicated Optical Gate / Encoder:** Part arrival timing relies on frame-voting + cooldown (`DISPATCH_COOLDOWN_MS`) rather than an IR break-beam sensor or belt encoder. *Future:* add an IR trigger sensor and closed-loop homing switch for the tri-arm stepper.
- **Fixed 3-Class Model:** Currently sorts `ball`, `cube`, and `pyramid`. *Future:* retrain with additional manufacturing part SKUs and export `.STEP` parametric CAD assemblies alongside the manufacturing DXF/STL files.
- **Open-Loop Stepper Homing:** Assumes the tri-arm starts at the `ball` bucket (`0°`) on power-up. *Future:* add a Hall-effect or optical home sensor.
- **Conveyor Speed Sync:** Conveyor motor is powered independently rather than PWM-paused during alert state. *Future:* add a MOSFET relay gate driven from a spare ESP32 GPIO to auto-halt the belt on batch-limit alerts.

## Repository Structure
```text
Hardware_Hackathon4.0_EYEON/
├── README.md                          # Main project documentation
├── pcb/                               # KiCad 10 PCB, Gerbers, SVG preview & docs
├── cad/                               # 22 laser-cut DXFs, 12 STLs, combined bed STL & preview
├── firmware/                          # Dual-MCU Arduino firmware (ESP32-CAM + ESP32-38P)
├── ml_model/                          # Edge Impulse library (.zip) & extracted metadata headers
├── dataset/                           # 296 real 240x240 training images (ball/cube/pyramid)
├── docs/                              # Architecture diagram, BOM, wiring, task plan & checklist
└── media/                             # Drop-in folders for team/prototype photos & FirmGen exports
```

## Pre-Submission Checklist
See [`docs/SUBMISSION_CHECKLIST.md`](docs/SUBMISSION_CHECKLIST.md) for full details.
- [x] Public GitHub repository `Hardware_Hackathon4.0_EYEON`
- [x] Detailed `README.md` (problem, target users, build steps, wiring/BOM, limitations)
- [x] KiCad PCB source + Gerber files (`pcb/bramahastra.kicad_pcb`, `pcb/gerbers/`)
- [x] Dual-MCU firmware source code + Edge Impulse library + 296-image dataset
- [x] Engineering task plan (`docs/DEVELOPMENT_PLAN.md`)
- [x] CAD manufacturing files (22 DXFs + 12 individual STLs + combined bed STL)
- [ ] **Add manually:** Real CraftifAI **FirmGen exported chat file** → `media/firmgen/`
- [ ] **Add manually:** Real **FirmGen task list screenshots** → `media/firmgen/` and link here
- [ ] **Add manually:** Original **`.STEP` CAD files** (if available from your CAD software) → `cad/`
- [ ] **Add manually:** **4–6 project photos** (including 1 team group photo!) → `media/photos/`
- [ ] **Add manually:** **1–2 min Demo Video link** (YouTube / Drive)
- [ ] **Submit:** Hackathon feedback form
