# Wiring & Pinout Guide — EYEON (`BRAMHASTRA` PCB)

Every connection below is verified directly against the routed copper nets in **[`pcb/bramahastra.kicad_pcb`](../pcb/bramahastra.kicad_pcb)**.

## 1. Power Distribution
| Terminal | Pin 1 | Pin 2 | Connected Nets | Notes |
|---|---|---|---|---|
| `J10` (`PWR_5V_LOGIC`) | `+5V` | `GND` | `J1` Pin 19 (`5V`), `J1` Pin 14 / `J2` Pin 13 & 19 (`GND`) | Powers the 38-pin ESP32 DevKit (onboard LDO provides `+3V3` rail) |
| `J9` (`PWR_12V_MOT`) | `+12V` | `GND` | `J4` Pin 1 (`VMOT`), common `GND` | Powers the NEMA 17 stepper via A4988 |

> **Important:** Both `J9` and `J10` share a **common `GND`** plane/net on the PCB. Set the A4988 `Vref` current-limit potentiometer **before** connecting the NEMA 17 motor.

## 2. 38-Pin ESP32 DevKit (`J1` Left & `J2` Right)
Orientation: **`ESP32 USB (BOT)`** — USB port faces the bottom edge between `J9` and `J10`.

| Socket & Pin | ESP32 Pin | PCB Net | Connected To |
|---|---|---|---|
| `J1` Pin 1 | `3V3` | `+3V3` | `J4` Pin 7 (A4988 `VDD`), `J6` Pin 1 (I2C) |
| `J1` Pin 7 | `GPIO32` | `LED_SIG` | `R1` (220 Ω) → `J7` Pin 1 (`LED_ANODE`) |
| `J1` Pin 9 | `GPIO25` | `STEP_STEP` | `J3` Pin 7 (A4988 `STEP`) |
| `J1` Pin 10 | `GPIO26` | `STEP_DIR` | `J3` Pin 8 (A4988 `DIR`) |
| `J1` Pin 11 | `GPIO27` | `STEP_EN` | `J3` Pin 1 (A4988 `EN`, active LOW) |
| `J1` Pin 14 | `GND` | `GND` | Ground rail |
| `J1` Pin 19 | `5V / VIN` | `+5V` | `J10` Pin 1 (`+5V` input) |
| `J2` Pin 8 | `GPIO16` | `ESP_RX2` | `J13` Pin 1 (`CAM_RX_JMP`) → `J11` Pin 2 (`CAM_U0T`) |
| `J2` Pin 9 | `GPIO17` | `ESP_TX2` | `J12` Pin 1 (`CAM_TX_JMP`) → `J11` Pin 3 (`CAM_U0R`) |
| `J2` Pin 13 | `GND` | `GND` | Ground rail |
| `J2` Pin 14 | `GPIO21` | `I2C_SDA` | `J6` Pin 4 (ESP32-CAM I2C SDA) |
| `J2` Pin 17 | `GPIO22` | `I2C_SCL` | `J6` Pin 3 (ESP32-CAM I2C SCL) |
| `J2` Pin 18 | `GPIO23` | `BUZZ_SIG` | `J8` Pin 1 (Active Buzzer `+`) |
| `J2` Pin 19 | `GND` | `GND` | Ground rail |

*(Note: `J2` is rotated 180° in the KiCad footprint layout, so `J2` Pin 19 is at the top opposite `J1` Pin 1, and `J2` Pin 1 is at the bottom opposite `J1` Pin 19.)*

## 3. A4988 Stepper Driver (`J3` / `J4`) & NEMA 17 (`J5`)
- **Logic Side (`J3`):**
  - Pin 1: `EN` ← `GPIO27`
  - Pins 5 & 6: `RST` and `SLP` are **bridged together on the PCB** (`A4988_RST_SLP`)
  - Pin 7: `STEP` ← `GPIO25`
  - Pin 8: `DIR` ← `GPIO26`
- **Power / Motor Side (`J4`):**
  - Pin 1: `VMOT` (`+12V` from `J9`)
  - Pin 2: `GND` (motor)
  - Pin 3: `2B` → `J5` Pin 4
  - Pin 4: `2A` → `J5` Pin 3
  - Pin 5: `1A` → `J5` Pin 1
  - Pin 6: `1B` → `J5` Pin 2
  - Pin 7: `VDD` (`+3V3`)
  - Pin 8: `GND` (logic)
- **NEMA 17 Header (`J5` silkscreen `1A 1B 2A 2B`):** Pin 1 = Coil A+, Pin 2 = Coil A-, Pin 3 = Coil B+, Pin 4 = Coil B-.

## 4. ESP32-S CAM Inter-MCU Headers (`J6`, `J11`, `J12`, `J13`)
- **Primary I2C (`J6` silkscreen `I2C (3V,G,SCL,SDA)`):**
  - Pin 1: `+3V3` → ESP32-CAM `3V3` (or power CAM separately via stable 5 V with common GND)
  - Pin 2: `GND` → ESP32-CAM `GND`
  - Pin 3: `SCL` → ESP32-CAM `GPIO15` (configured in `esp32_cam_classifier.ino`)
  - Pin 4: `SDA` → ESP32-CAM `GPIO14` (configured in `esp32_cam_classifier.ino`)
- **Optional UART2 (`J11` silkscreen `CAM (G,T,R,NC)`):**
  - Pin 1: `GND`, Pin 2: `CAM_U0T` (via jumper `J13` → `GPIO16`), Pin 3: `CAM_U0R` (via jumper `J12` → `GPIO17`), Pin 4: `NC`
  - **Pull `J12` and `J13` jumper caps when flashing!**

## 5. Alert Outputs (`J7`, `J8`)
- **LED (`J7` silkscreen `LED +/-`):** Pin 1 = Anode (fed from `GPIO32` through `R1` 220 Ω), Pin 2 = Cathode (`GND`)
- **Buzzer (`J8` silkscreen `BUZZ +/-`):** Pin 1 = Positive (`GPIO23`), Pin 2 = Negative (`GND`)
