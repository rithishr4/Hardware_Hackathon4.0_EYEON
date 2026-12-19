# Bill of Materials (BOM) — EYEON

Component list compiled directly from **[`pcb/bramahastra.kicad_pcb`](../pcb/bramahastra.kicad_pcb)**, **[`cad/`](../cad/)**, and the system description.

## 1. Custom PCB Components (`BRAMHASTRA`)
| Ref | Qty | Part / Value | Footprint / Spec | Purpose |
|---|---:|---|---|---|
| PCB | 1 | `BRAMHASTRA` Custom Carrier Board | `105.1 × 75.1 mm`, 2-layer FR4, 1.6 mm | Interconnects ESP32-38P, A4988, CAM, alerts & power |
| `J1`, `J2` | 2 | `PinSocket_1x19_P2.54mm` (female) | 2.54 mm pitch, vertical THT | Pluggable socket for 38-pin ESP32 DevKit |
| `J3`, `J4` | 2 | `PinSocket_1x08_P2.54mm` (female) | 2.54 mm pitch, vertical THT | Pluggable socket for A4988 driver module |
| `J5` | 1 | `PinHeader_1x04_P2.54mm` (male) | 2.54 mm pitch, vertical THT | NEMA 17 stepper coil connector (`1A 1B 2A 2B`) |
| `J6` | 1 | `PinSocket_1x04_P2.54mm` (female) | 2.54 mm pitch, vertical THT | ESP32-CAM I2C header (`3V3, GND, SCL, SDA`) |
| `J7` | 1 | `PinSocket_1x02_P2.54mm` (female) | 2.54 mm pitch, vertical THT | External alert LED header (`+/-`) |
| `J8` | 1 | `PinSocket_1x02_P2.54mm` (female) | 2.54 mm pitch, vertical THT | External active buzzer header (`+/-`) |
| `J9`, `J10` | 2 | `TerminalBlock_Phoenix_MKDS-1,5-2-5.08` | 2-pin, 5.08 mm pitch, horizontal | Power inputs (`J9`: `+12V` motor, `J10`: `+5V` logic) |
| `J11` | 1 | `PinSocket_1x04_P2.54mm` (female) | 2.54 mm pitch, vertical THT | Optional ESP32-CAM UART header (`GND, TX, RX, NC`) |
| `J12`, `J13` | 2 | `PinHeader_1x02_P2.54mm` + shunt | 2.54 mm pitch + jumper cap | Flashing isolation jumpers (`ESP_TX2`/`ESP_RX2`) |
| `R1` | 1 | `220 Ω` Resistor (0.25 W) | Axial DIN0207, 7.62 mm pitch | Current limiting resistor for alert LED |

## 2. Active Modules & Actuators
| Qty | Component | Specification | Approx. Unit Cost (INR) |
|---:|---|---|---:|
| 1 | **ESP32-S CAM (AI-Thinker)** + OV2640 | MCU 1, PSRAM enabled (runs `team77pcbcupid`) | ₹450 – ₹600 |
| 1 | **ESP32 DevKit (38-Pin)** | MCU 2, plugs into `J1`/`J2` (USB facing bottom) | ₹350 – ₹450 |
| 1 | **A4988 Stepper Motor Driver** + heatsink | Plugs into `J3`/`J4` (`RST` & `SLP` bridged on PCB) | ₹120 – ₹180 |
| 1 | **NEMA 17 Bipolar Stepper Motor** | 1.8°/step (200 steps/rev), 12 V, 4-wire (`1A/1B/2A/2B`) | ₹650 – ₹900 |
| 1 | **Conveyor Belt Drive Motor** | Geared DC motor (powering belt roller) | ₹150 – ₹350 |
| 1 | **5 mm Alert LED** | Any color (driven via `R1` 220 Ω on `J7`) | ₹5 |
| 1 | **Active Buzzer (3.3 V / 5 V)** | Driven directly via `GPIO23` on `J8` | ₹20 – ₹40 |
| 1 | **12 V DC Power Supply (2 A+)** | Motor rail (`J9`) | ₹250 – ₹400 |
| 1 | **5 V DC Power Supply (2 A+)** | Logic rail (`J10`) — or 12 V→5 V buck converter | ₹150 – ₹250 |

## 3. Mechanical & Fasteners
| Qty | Part | Notes |
|---:|---|---|
| 1 set | Laser-cut conveyor & tri-arm parts | 22 DXF files in [`cad/laser_cut_DXF/`](../cad/laser_cut_DXF/) (3–4 mm acrylic / MDF) |
| 1 set | 3D-printed parts (12 STLs) | Combined bed in [`cad/all_3D_print_parts_even_v2.stl`](../cad/all_3D_print_parts_even_v2.stl) |
| 4 | M3 screws + standoffs | For PCB mounting holes `H1`–`H4` (3.2 mm drill) |
| 1 lot | Jumper wires & flexible belt material | DuPont F–F / F–M wires, conveyor belt strip, 3 sorting buckets |
