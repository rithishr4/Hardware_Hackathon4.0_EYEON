# BRAMHASTRA — Custom ESP32-38P Carrier PCB

Designed in **KiCad 10** (`10.0.8`) for the **EYEON** automated sorting platform.

![BRAMHASTRA PCB Layout Preview](pcb_preview.svg)

## Files
| File | Description |
|---|---|
| [`bramahastra.kicad_pcb`](bramahastra.kicad_pcb) | Editable KiCad 10 PCB source file |
| [`bramahastra_gerbers.zip`](bramahastra_gerbers.zip) | Ready-to-order Gerber & drill package |
| [`gerbers/`](gerbers/) | Extracted Gerbers (`F_Cu`, `B_Cu`, `F_Mask`, `B_Mask`, `F_Silkscreen`, `B_Silkscreen`, `Edge_Cuts`, `.drl`, `-job.gbrjob`) |
| [`pcb_preview.svg`](pcb_preview.svg) | Vector layout preview generated directly from `bramahastra.kicad_pcb` |

## Board Specifications (`bramahastra-job.gbrjob`)
- **Project Name:** `bramahastra`
- **Silkscreen Title:** `BRAMHASTRA - ESP32 38P` (`LionCircuits` logo included)
- **Dimensions:** `105.1 × 75.1 mm`
- **Layers:** 2-layer FR4 (`F.Cu`, `B.Cu`)
- **Board Thickness:** `1.6 mm` (dielectric `1.51 mm` FR4, `0.035 mm` / 1 oz copper per layer, `0.01 mm` soldermask)
- **Design Rules:** Min trace width `0.3 mm`, min pad-to-pad / track-to-track / pad-to-track clearance `0.254 mm`
- **Routing Summary:** 69 copper segments (`F.Cu`: 37, `B.Cu`: 32), 0 vias, trace widths `0.3 mm` (43 signals), `0.6 mm` (7), `1.2 mm` (19 power/motor)
- **Mounting Holes:** 4× M3 non-plated (`3.2 mm` drill, `H1`–`H4`)

## Footprints & Connector Map
| Ref | Value | Footprint | Purpose / Pins |
|---|---|---|---|
| `J1` | `ESP32_38P_LEFT` | `PinSocket_1x19_P2.54mm` | Left header of 38-pin ESP32 DevKit (`1:+3V3`, `7:LED_SIG`, `9:STEP_STEP`, `10:STEP_DIR`, `11:STEP_EN`, `14:GND`, `19:+5V`) |
| `J2` | `ESP32_38P_RIGHT` | `PinSocket_1x19_P2.54mm` (rot 180°) | Right header of 38-pin ESP32 DevKit (`8:ESP_RX2`, `9:ESP_TX2`, `13:GND`, `14:I2C_SDA`, `17:I2C_SCL`, `18:BUZZ_SIG`, `19:GND`) |
| `J3` | `A4988_LEFT_1x8` | `PinSocket_1x08_P2.54mm` | A4988 logic side (`1:STEP_EN`, `5–6:A4988_RST_SLP` bridged, `7:STEP_STEP`, `8:STEP_DIR`) |
| `J4` | `A4988_RIGHT_1x8` | `PinSocket_1x08_P2.54mm` | A4988 power/motor side (`1:+12V`, `2:GND`, `3:MOT_2B`, `4:MOT_2A`, `5:MOT_1A`, `6:MOT_1B`, `7:+3V3`, `8:GND`) |
| `J5` | `NEMA17_COILS` | `PinHeader_1x04_P2.54mm` | Stepper motor output (`1:1A`, `2:1B`, `3:2A`, `4:2B`) |
| `J6` | `I2C_FEMALE_4P` | `PinSocket_1x04_P2.54mm` | Primary ESP32-CAM I2C link (`1:+3V3`, `2:GND`, `3:I2C_SCL`, `4:I2C_SDA`) |
| `J7` | `LED_FEMALE_2P` | `PinSocket_1x02_P2.54mm` | Status/alert LED (`1:LED_ANODE`, `2:GND`) |
| `J8` | `BUZZER_FEMALE_2P` | `PinSocket_1x02_P2.54mm` | Active buzzer (`1:BUZZ_SIG`, `2:GND`) |
| `J9` | `PWR_12V_MOT` | `TerminalBlock_Phoenix_MKDS-1,5-2-5.08` | External `+12V` motor supply (`1:+12V`, `2:GND`) |
| `J10` | `PWR_5V_LOGIC` | `TerminalBlock_Phoenix_MKDS-1,5-2-5.08` | External `+5V` logic supply (`1:+5V`, `2:GND`) |
| `J11` | `CAM_UART_4P` | `PinSocket_1x04_P2.54mm` | Backup/flashing UART header (`1:GND`, `2:CAM_U0T`, `3:CAM_U0R`, `4:NC`) |
| `J12` | `CAM_TX_JMP` | `PinHeader_1x02_P2.54mm` | Jumper bridging `ESP_TX2` ↔ `CAM_U0R` |
| `J13` | `CAM_RX_JMP` | `PinHeader_1x02_P2.54mm` | Jumper bridging `ESP_RX2` ↔ `CAM_U0T` |
| `R1` | `220R` | `R_Axial_DIN0207_P7.62mm` | Current-limiting resistor between `LED_SIG` and `LED_ANODE` |
| `H1–H4` | `M3_Hole` | `MountingHole_3.2mm_M3` | Corner mounting holes |

## Important Hardware Notes
- **Silkscreen warning:** `PULL J12/J13 TO FLASH` — remove both jumpers when flashing either MCU over USB so UART lines don't contend.
- **USB Orientation:** `ESP32 USB (BOT)` — orient the 38-pin ESP32 DevKit with its USB port facing the bottom edge (between `J9` and `J10`).
- **A4988 `RST` & `SLP`:** Internally bridged on the PCB (`A4988_RST_SLP`), so the driver wakes automatically when powered.
- **Note:** KiCad schematic (`.kicad_sch`) and `.kicad_pro` were not included in the uploaded package; only the routed `.kicad_pcb` and Gerbers are stored here.
