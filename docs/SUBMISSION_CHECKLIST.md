# Hardware Hackathon 4.0 — Pre-Submission Checklist (`EYEON`)

**Repository:** https://github.com/rithishr4/Hardware_Hackathon4.0_EYEON  
**Submission Window:** 12:00 PM – 1:00 PM

## Completed & Pushed to Repository
- [x] **Public GitHub repository** named `Hardware_Hackathon4.0_EYEON`
- [x] **Detailed `README.md`** covering problem statement, target users, system architecture, build steps, BOM, wiring, limitations, and direct links
- [x] **PCB source + Gerber files** ([`pcb/bramahastra.kicad_pcb`](../pcb/bramahastra.kicad_pcb), [`pcb/gerbers/`](../pcb/gerbers/), [`pcb/bramahastra_gerbers.zip`](../pcb/bramahastra_gerbers.zip), [`pcb/pcb_preview.svg`](../pcb/pcb_preview.svg))
- [x] **Firmware source code** ([`firmware/esp32_cam_classifier/`](../firmware/esp32_cam_classifier/), [`firmware/esp32_controller/`](../firmware/esp32_controller/), [`firmware/README.md`](../firmware/README.md))
- [x] **Edge Impulse ML library & metadata** ([`ml_model/`](../ml_model/))
- [x] **Training dataset** — 296 real `240×240` images ([`dataset/`](../dataset/))
- [x] **CAD manufacturing files** — 22 DXFs + 12 STLs + combined bed STL ([`cad/`](../cad/))
- [x] **Engineering docs** — [`docs/BOM.md`](BOM.md), [`docs/WIRING.md`](WIRING.md), [`docs/architecture_diagram.svg`](architecture_diagram.svg), [`docs/DEVELOPMENT_PLAN.md`](DEVELOPMENT_PLAN.md)

## Remaining Manual Items (Team Action Required Before 1:00 PM)
These items require genuine assets from your team/tools and were **intentionally not fabricated**:

1. [ ] **FirmGen Exported Chat File** — In CraftifAI FirmGen Home screen, click **Export Chat** (top-right), save to [`media/firmgen/`](../media/firmgen/), commit & push.
2. [ ] **FirmGen Task List Screenshots** — Take screenshots of FirmGen's generated plan & iteration history, place in [`media/firmgen/`](../media/firmgen/), and embed them in the root [`README.md`](../README.md).
3. [ ] **CAD `.STEP` Files** — Export `.STEP` assembly/part files from your CAD software (Fusion 360 / SolidWorks / Onshape / FreeCAD) into [`cad/`](../cad/) and link them in `README.md`. *(Manufacturing `.STL` and `.DXF` files are already uploaded.)*
4. [ ] **4–6 Real Project Photos (incl. 1 Team Group Photo)** — Place photos in [`media/photos/`](../media/photos/) and embed them in the root `README.md`.
5. [ ] **1–2 min Demo Video** — Upload to YouTube (Unlisted/Public) or Google Drive and add the link to the root `README.md`.
6. [ ] **Feedback Form** — Complete the organizers' feedback form sent at lunch.
