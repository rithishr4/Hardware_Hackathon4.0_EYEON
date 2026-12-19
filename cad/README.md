# Mechanical & CAD Files — Conveyor Belt & Tri-Arm Sorter

Manufacturing files for the **EYEON** benchtop conveyor belt, camera & background stands, and 3-cup rotary sorter assembly.

![CAD Isometric Preview](cad_preview.svg)

## Included Archives & Files
| Path | Count | Description |
|---|---|---|
| [`all_3D_print_parts_even_v2.stl`](all_3D_print_parts_even_v2.stl) | 1 | Combined print bed STL (`232.0 × 232.0 × 53.0 mm`, `9,462` triangles — fits standard `235×235 mm` printers) |
| [`cvbelt_laser_and_print_parts.zip`](cvbelt_laser_and_print_parts.zip) | 1 | Original archive containing all DXF and STL files |
| [`laser_cut_DXF/`](laser_cut_DXF/) | 22 | Laser-cut DXF profiles (beds, side plates, runners, splices, rear base, backdrop, tri-arm holder) |
| [`3D_print_STL/`](3D_print_STL/) | 12 | Individual 3D-printable STL meshes |

## Individual 3D-Print Parts (`3D_print_STL/`)
| File | Dimensions (mm) | Triangles | Purpose |
|---|---|---|---|
| `tri_arm_seg_cup1.stl` | `35.0 × 35.0 × 45.0` | 1,536 | Rotary sorter cup #1 (`ball`) |
| `tri_arm_seg_cup2.stl` | `35.0 × 35.0 × 45.0` | 1,536 | Rotary sorter cup #2 (`cube`) |
| `tri_arm_seg_cup3.stl` | `35.0 × 35.0 × 45.0` | 1,536 | Rotary sorter cup #3 (`pyramid`) |
| `cvbelt_cam_stand.stl` | `63.5 × 30.0 × 114.0` | 92 | ESP32-S CAM mounting stand |
| `cvbelt_bg_stand.stl` | `60.0 × 30.0 × 79.0` | 44 | Backdrop board stand |
| `cvbelt_cradle.stl` | `28.4 × 18.0 × 91.3` | 588 | Structural cradle / support |
| `cvbelt_plate3_L.stl` | `110.0 × 90.0 × 8.0` | 718 | Conveyor side plate 3 (Left) |
| `cvbelt_plate3_R.stl` | `110.0 × 90.0 × 8.0` | 720 | Conveyor side plate 3 (Right) |
| `cvbelt_drive_roller.stl` | `12.0 × 32.0 × 12.0` | 644 | Belt drive roller |
| `cvbelt_idler_roller.stl` | `12.0 × 32.0 × 12.0` | 512 | Belt idler roller |
| `cvbelt_axle_pin.stl` | `4.0 × 53.0 × 4.0` | 932 | Roller axle pin |
| `cvbelt_drive_pin.stl` | `8.0 × 10.5 × 8.0` | 508 | Drive coupling pin |

## Laser-Cut DXF Profiles (`laser_cut_DXF/`)
- **Conveyor Beds:** `cvbelt_bed1.dxf`, `cvbelt_bed2.dxf`, `cvbelt_bed3.dxf`
- **Side Plates:** `cvbelt_plate1_L.dxf`, `cvbelt_plate1_R.dxf`, `cvbelt_plate2_L.dxf`, `cvbelt_plate2_R.dxf`
- **Runners:** `cvbelt_runner2_L.dxf`, `cvbelt_runner2_R.dxf`, `cvbelt_runner3_L.dxf`, `cvbelt_runner3_R.dxf`
- **Splices:** `cvbelt_plate_splice1..4.dxf`, `cvbelt_runner_splice1..4.dxf`
- **Base & Backdrop:** `cvbelt_base_rear.dxf`, `cvbelt_bg_board.dxf`
- **Rotary Sorter Hub:** `tri_arm_seg_holder.dxf` (3-arm hub mounting `tri_arm_seg_cup1..3` on the NEMA 17 shaft)

## Fabrication Recommendations
- **3D Printing:** PLA / PETG, `0.2 mm` layer height, `20–25%` infill, 3 walls. Print `cvbelt_axle_pin.stl` and `cvbelt_drive_pin.stl` horizontally or with higher infill (`50%+`) for shear strength.
- **Laser Cutting:** `3 mm` or `4 mm` acrylic / MDF / plywood (verify slot kerf against your sheet thickness before cutting).

## Note on `.STEP` Files
The hackathon checklist asks for `.STEP` CAD files. Because only manufacturing **`.STL`** and **`.DXF`** exports were provided during upload (no native parametric CAD source or FreeCAD/STEP exporter in this environment), please export `.STEP` versions from your original CAD software (Fusion 360 / SolidWorks / Onshape / FreeCAD) and place them directly in this `cad/` folder before final submission.
