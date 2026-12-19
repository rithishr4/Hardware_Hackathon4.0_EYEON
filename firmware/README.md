# Firmware Documentation — EYEON Dual-MCU Architecture

Two Arduino/ESP32 sketches written directly against the **`BRAMHASTRA`** KiCad PCB netlist ([`pcb/bramahastra.kicad_pcb`](../pcb/bramahastra.kicad_pcb)) and the uploaded **Edge Impulse** inference library ([`ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip`](../ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip)).

| Folder | Target Board | Role |
|---|---|---|
| [`esp32_cam_classifier/`](esp32_cam_classifier/esp32_cam_classifier.ino) | AI-Thinker ESP32-CAM (MCU 1) | Captures `240×240` JPEG frames, resizes to `96×96` RGB, runs Edge Impulse inference (`ball` / `cube` / `pyramid`), votes/debounces, and sends classification results to MCU 2 |
| [`esp32_controller/`](esp32_controller/esp32_controller.ino) | 38-Pin ESP32 DevKit (MCU 2 on BRAMHASTRA) | Receives classifications via I2C (or UART2), drives A4988 + NEMA 17 tri-arm sorter, tracks counts & batch limits in NVS, drives LED + buzzer alerts, and hosts the live Wi-Fi Web Dashboard |

## Required Libraries & Board Settings
1. **ESP32 Board Package:** Espressif ESP32 (`2.x` or `3.x`) via Arduino Boards Manager.
2. **Edge Impulse Library (MCU 1 only):**
   `Sketch → Include Library → Add .ZIP Library…` → select [`../ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip`](../ml_model/ei-team77pcbcupid-arduino-1.0.2-impulse-#1.zip).
3. **Board settings:**
   - **MCU 1 (`esp32_cam_classifier.ino`):** `AI Thinker ESP32-CAM`, PSRAM: `Enabled`, Partition Scheme: `Huge APP (3MB No OTA/1MB SPIFFS)`.
   - **MCU 2 (`esp32_controller.ino`):** `ESP32 Dev Module`, Flash Size: `4MB`.

> **WARNING — Flashing:** As silkscreened on the BRAMHASTRA PCB (`PULL J12/J13 TO FLASH`), disconnect jumpers **`J12`** and **`J13`** before uploading firmware if the ESP32-CAM is wired to `J11`.

## Inter-MCU Communication Protocol
### Option A — I2C (`USE_I2C_LINK = 1`, Default, Connector `J6`)
- **Bus:** `100 kHz`, MCU 2 Slave Address **`0x42`** (`GPIO21` SDA, `GPIO22` SCL)
- **Frame (3 bytes):** `[class_id, confidence_pct, checksum]`
  - `class_id`: `0` = `ball`, `1` = `cube`, `2` = `pyramid`
  - `confidence_pct`: integer `0..100`
  - `checksum`: `(class_id ^ confidence_pct ^ 0xA5) & 0xFF`

### Option B — UART2 (`USE_I2C_LINK = 0`, Connector `J11` via `J12`/`J13`)
- **Baud:** `115200 8N1` (`GPIO16` RX2, `GPIO17` TX2)
- **Line format:** `SORT:<label>,<confidence_pct>\n` (e.g., `SORT:ball,94\n`)

## Web Dashboard & REST API (MCU 2)
By default MCU 2 connects to `WIFI_STA_SSID` if configured, or launches a SoftAP:
- **SSID:** `EYEON-Sorter`
- **Password:** `eyeon1234`
- **URL:** `http://192.168.4.1/`

| Endpoint | Method | Description |
|---|---|---|
| `/` | `GET` | Live dark-mode operator dashboard (auto-polls every 1s) |
| `/api/status` | `GET` | JSON counts, limits, alert state, last detected shape & confidence |
| `/api/limits?ball=10&cube=10&pyramid=10` | `POST` | Update per-shape batch caps (`0` = unlimited, saved to NVS) |
| `/api/reset` | `POST` | Clear all counts & disarm active batch-limit alerts |
| `/api/silence` | `POST` | Silence the buzzer while keeping LED blinking until reset |
| `/api/sort?id=0\|1\|2` | `POST` | Benchtop test trigger: rotate sorter to bucket & increment count |

## Calibration Notes
- **Stepper microstepping:** Update `MICROSTEPS` in `esp32_controller.ino` to match your A4988 `MS1–MS3` jumpers (`1`, `2`, `4`, `8`, or `16`).
- **Sorting speed / torque:** Adjust `STEP_DELAY_US` (default `1400 µs` half-period).
- **Camera threshold & cooldown:** Tune `CONFIDENCE_THRESHOLD` (`0.70`), `VOTE_FRAMES` (`2`), and `DISPATCH_COOLDOWN_MS` (`1800 ms`) to match your conveyor belt speed.
