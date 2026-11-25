# Phase 6 visual review

Eight docs/06 camera marks were rendered with `Tools/shots.ps1 -Factory` (D3D11, 1280 × 720, engine default quality, FXAA) on `L_Factory_Persistent`. Every image below was inspected after the final fixes.

| Mark | Observed | Fixes made during review |
|---|---|---|
| [Cell_Orbit_Default](GATE-06/Cell_Orbit_Default.png) | The cell is the focus. Visible: the table, three bins, arm, pillars, belt, light curtain, stack light, operator, teach pendant and wire-mesh fence, with hall signage and Cell 03 behind. | Codex's first captures were washed out (pre-shader-compile frames). The regenerated factory renders correctly. |
| [Cell_Top](GATE-06/Cell_Top.png) | Plan view with the stop zone, slow zone, bins, pillars, belt and guard station. The parts are still queued on the feed. | None. |
| [Gripper_Cam](GATE-06/Gripper_Cam.png) | The gripper closes on a red Sierpinski part. The HUD reads GRASP and Vision: Red, and the grasp cone is green. | At 0.75 s the Enhanced conveyor had not delivered a part, so the view was an empty table. The factory shot now runs 2.6 s. |
| [Hall_Wide](GATE-06/Hall_Wide.png) | Neighbouring cells 02/03, storage racks with cartons, crane bridge, ducting, roof trusses, dock door with truck, walkways and lane markings. | None. |
| [ControlRoom_View](GATE-06/ControlRoom_View.png) | View from the mezzanine office through mullioned glass onto the live cell, the neighbouring cells and the hall. | The shared unlit glass tint flooded the view in cyan (through-glass floor G 169 vs 126 beside it). Office windows now use a dark `MI_pane`, and skylights keep `MI_glass`. |
| [Dock_Exterior](GATE-06/Dock_Exterior.png) | The whole truck (cab, box, wheels), yard, light masts, sky, open roller door and the hall interior. | The eye stood beside the cab and cropped the truck. The mark was moved back to (3550,-1600,300). |
| [Operator_FirstPerson_ZoneEdge](GATE-06/Operator_FirstPerson_ZoneEdge.png) | Eye height (165 cm) at the table edge, just outside the stop ring. The bins, arm base, pillar and zone rings read clearly. | The teach pendant sat on the sight line and filled a third of the frame. The eye was moved to (-160,-300,40). |
| [Night_Theme_Cell](GATE-06/Night_Theme_Cell.png) | Dark hall and windows, with the cell lit by practical lights. The stack light and the HUD remain readable. | The Night theme only dimmed a low (12°) sun, and the unshadowed fill still lit the hall like day. Themes now own the fill light and the practical scale (Night: 0.12 lux moon, 0.18 fill, 2.4× practicals). |
| [Rain_Theme_Dock](GATE-06/Rain_Theme_Dock.png) (extra) | The dock camera under the Rain theme. Shows rain streaks over the yard, a grey overcast sky, a wet-dark yard and fog softening the hall interior. | New mark, added to `shots.ps1 -Factory`. |

One process issue was found during review. Running `scalability 0` for performance measurement saved Low settings into `Saved/Config/WindowsEditor/GameUserSettings.ini`, and the next capture set rendered without shadows at half resolution. Those images were discarded. `perf.ps1` now restores the file, and the set above was captured after the restore.

## Recapture after the environment validator (same day)
`Tools/validate/environment.py` found floating and clipping props, and the fixes changed the geometry. All nine marks were recaptured and inspected again. The visible changes:
- Hall_Wide: the crane bridge now spans the hall on runway beams carried by the end columns, the ducts hang on rods, and the lights hang from the trusses.
- Cell_Orbit_Default and Night_Theme_Cell: the MERIDIAN board stands on two posts.
- Dock_Exterior and Rain_Theme_Dock: the truck's tyres sit on the yard and the dock door reaches its header.
- The rack cartons now sit on their decks (Hall_Wide foreground).

Gripper_Cam, Cell_Top, ControlRoom_View and Operator_FirstPerson_ZoneEdge are unchanged in content. No new artefacts were found.
