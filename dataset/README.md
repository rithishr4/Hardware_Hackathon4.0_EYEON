# Training Dataset — `ball` / `cube` / `pyramid`

Real camera images captured for training the **Edge Impulse** (`team77pcbcupid`) shape classifier on the **EYEON** conveyor rig.

## Dataset Summary
| Class Folder | Image Count | Resolution | Format | Total Size | Share |
|---|---:|---|---|---:|---:|
| [`ball/`](ball/) | **85** | `240 × 240` | JPEG | `298.0 KB` | 28.7% |
| [`cube/`](cube/) | **131** | `240 × 240` | JPEG | `324.8 KB` | 44.3% |
| [`pyramid/`](pyramid/) | **80** | `240 × 240` | JPEG | `202.2 KB` | 27.0% |
| **Total** | **296** | `240 × 240` | JPEG | **`825.0 KB`** | **100%** |

## Notes
- All images are captured at `240 × 240` (matching `FRAMESIZE_240X240` in `firmware/esp32_cam_classifier/esp32_cam_classifier.ino`) and downscaled inside Edge Impulse / firmware to `96 × 96` RGB.
- Slight class imbalance exists (`cube` has 131 samples vs. 85 `ball` and 80 `pyramid`); future dataset iterations should balance all three classes and add varied lighting angles / partial occlusions.
