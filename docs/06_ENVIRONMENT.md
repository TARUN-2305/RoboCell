# 06: ENVIRONMENT: the world around the cell (Phase 6)

Goal: the cell sits inside a believable, lived-in **factory campus**: hall, loading dock, control room, neighbouring cells,
storage, yard and sky. Never a grey void. It must read well from all 3 game cameras and from the first-person operator view.

## Delivery strategy (two tiers, so quality never depends on downloads)
- **Tier A (guaranteed, ships by default):** procedural modular kit built from Engine basic shapes + generated materials,
  decals, instancing and strong lighting. Must look good on its own.
- **Tier B (optional upgrade):** user-supplied permissively licensed packs placed in `Content/RoboCell/ThirdParty/`.
  Mapped through `UPropSwapTable` (prop-id → mesh/material) so swapping needs **no code changes**. Codex cannot log in to
  download marketplace assets; it prepares the table and a `docs/ASSET_SHOPPING_LIST.md` of what to fetch (categories +
  suggested search terms) for the user.

## Build method
- `UEnvironmentLayoutAsset` (data) lists zones, prop ids, transforms, rules. `ARoboCellEnvironment` spawns **instanced**
  static meshes (HISM/ISM) per prop id, tags obstacles, registers them to `URoboCellObstacleRegistry`.
- `RoboCellEditor` builder + Python script generates the persistent level and sublevels (`SL_Lighting/Hall/Cell/Exterior/Gameplay`) reproducibly. **No hand-placing.**
- Themes via `UEnvironmentThemeAsset`: **Day Shift**, **Night Shift**, **Rainy Dock** (sun angle, sky, fog, light colours, emissive intensity, ambient mix, window weather).

## Layout (cm, cell origin at (0,0,0), +X forward; adjust after audit but keep topology)
| Zone | Description | Must-have contents |
|---|---|---|
| **A. Robot cell** (≈ 6×6 m) | Heart of the game | Raised plinth for the arm, steel table with part tray, 3 coloured bins on pallet, perimeter **safety fence** with interlocked door, 2 E-stop posts, light curtain at conveyor opening, stack light on a pole, floor-mounted yellow/black hazard frame, teach pendant on a stand, tool rack |
| **B. Feed line** | Parts arrive | Conveyor (animated belt, rollers), part spawner chute, buffer bin; outbound conveyor/pallet exit |
| **C. Main hall** (≈ 40×28×9 m) | Shell | Concrete floor w/ painted walkways (green), keep-out zones (red), lane lines (yellow); steel trusses, roof panels, **skylights**, rows of industrial lights (emissive + real lights, budgeted), wall cladding, roller doors, columns with safety bollards, fire extinguisher stations, signage |
| **D. Neighbouring cells** (×3) | Life | Non-interactive arms in idle/loop animations (reuse arm rig, scripted), welding-spark VFX in one, parts bins, partial fences. Visible from the main cameras |
| **E. Storage & logistics** | Depth | Pallet racking with boxes (instanced), stacked pallets, crates, drum barrels, a **forklift** driving a spline path (hazard), parked pallet jack |
| **F. Overhead** | Motion | Gantry/bridge crane travelling slowly; ceiling fans; cable trays; ducting |
| **G. Control room** | Story | Glass-walled mezzanine room with desks, **wall monitors rendering live render-targets** (gripper cam, KPI dashboard, mini-map), a status board; player's "supervisor" viewpoint |
| **H. Loading dock & exterior** | Surroundings | Open roller door onto a dock with a **truck** (docks/undocks on timer), yard with fencing, light poles, distant simple city/industrial skyline, trees, sky atmosphere, volumetric clouds, weather (rain through the dock door in Rainy theme) |
| **I. Break area / training corner** | Academy | Whiteboard/signage showing theory (reach ring, IK diagram) used as an Academy backdrop |

## Materials (Tier A)
Parameterised master materials: `M_Concrete` (roughness variation, grime, painted-line mask), `M_PaintedMetal`, `M_Rubber`,
`M_Glass`, `M_EmissiveStrip`, `M_Hazard` (animated chevrons), `M_Conveyor` (scrolling), `M_Cardboard`, `M_Screen`. Use material
instances for variants. Decals for floor markings, scuffs, oil stains, arrows, numbers. Signs are generated textures/text render components.

## Lighting
Lumen GI; one directional + sky for daylight themes; interior light bands as emissive meshes with a limited number of real
rect/spot lights; skylight shafts; night theme relies on practical lights + local fog. Light-budget rule: ≤ N shadow-casting dynamic lights per view (N from docs/10). Set exposure range so the cell reads clearly in all themes. Post-process: restrained (mild bloom, vignette, colour grade per theme).

## Dynamic & ambient life
Conveyor belt motion; crane; forklift path (with beeping reverse); roller door open/close; neighbouring-cell loops; sparks, steam
vents, dust motes in skylight shafts; blinking indicator lights; monitor content; ceiling-fan rotation; truck docking event; day/night
cycle available in Sandbox; shift-time-of-day drives theme in campaign.

## Audio zones (see docs/08)
Reverberant hall bed; per-zone emitters (compressors, welding, conveyor hum, crane rumble, truck idle, rain); occlusion/attenuation
tuned so the cell's own sounds (motors, beeps) stay readable.

## Collision / navigation
All obstacles tagged and registered (docs/05 #8). Nav mesh covers walkways for the operator + NPCs; forklift uses a spline with stop-for-operator logic. Fence door and E-stops are interactable actors.

## Performance rules (see docs/10)
Instance everything repeatable; merge static clutter; LODs on all non-Nanite meshes; no per-prop Tick; cull far zones with distance culling; keep dynamic light count low; texture memory budget enforced by a validation script.

## Mandatory screenshot camera marks (`BP`-free: defined in the layout asset as named marks)
1. `Cell_Orbit_Default`, 2. `Cell_Top`, 3. `Gripper_Cam`, 4. `Hall_Wide` (shows neighbours, racks, crane),
5. `ControlRoom_View`, 6. `Dock_Exterior` (truck + yard + sky), 7. `Operator_FirstPerson_ZoneEdge`, 8. `Night_Theme_Cell`.
Render each headlessly (docs/09), inspect, fix issues, save to `docs/reviews/GATE-06/`.

## Environment acceptance
- [ ] All zones A–I exist and are reachable by the operator (except exterior)
- [ ] Zero holes/light leaks; no Z-fighting; no floating props (automated overlap/bounds validator)
- [ ] 3 themes work and are readable; cell remains the visual focus
- [ ] Obstacle-registry test: fence/pillar/bin/conveyor block the arm
- [ ] Meets performance budget in docs/10 on the target machine
- [ ] Prop swap table exists and is exercised by a test (swap one prop id)
