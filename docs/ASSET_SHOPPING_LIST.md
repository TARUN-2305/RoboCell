# Asset shopping list (Tier B, optional)

The factory ships with the generated Tier A kit (Engine basic shapes plus generated materials) and needs nothing from
this list. These packs are an optional visual upgrade. Agents cannot sign in to marketplaces, so a person has to
download them.

## Rules (docs/11)
- Use only a clear permissive licence: CC0, CC-BY (with the attribution recorded), or a marketplace licence that allows
  use in this project. Never use generative-AI assets unless the user supplies them with a licence record.
- Put each pack in `Content/RoboCell/ThirdParty/<Pack>/`, with its licence file beside it.
- Add a row to `docs/ASSET_LEDGER.md` (source URL, licence, attribution, where used). docs/11 requires one for every
  content asset. The ledger validator that enforces this is not written yet (BACKLOG), so check by hand for now.

## How a swap works (no code changes)
1. Import the mesh into `Content/RoboCell/ThirdParty/<Pack>/`.
2. Map the prop id to the mesh in `Content/RoboCell/ThirdParty/PropSwaps.json`, for example
   `{ "carton": "/Game/RoboCell/ThirdParty/Boxes/SM_Carton_A.SM_Carton_A", "packing_tape": null }`.
   A `null` value hides that kit batch.
3. Run `./Tools/factory.ps1`, then `./Tools/smoke.ps1`. The generator writes the mapping into `DA_PropSwaps`. A missing
   asset is reported and skipped, and the kit mesh stays in place.

At runtime, `ARoboCellEnvironment` fits each replacement's bounds into the kit shape's box, so the layout's sizes,
clearances and obstacle boxes stay true. The replacement also keeps its own materials. Collision is unaffected,
because obstacles come from the layout and not from the meshes. Each prop id is one instanced batch, so a pack mesh
should be a single static mesh with LODs (or Nanite) and no more than a few material slots.

## What to look for
Prop ids are the batch names in `Tools/factory_layout.py`. Priorities run from 1 (biggest visual gain) to 3.

| Pri | Prop ids | What it is | Suggested search terms | Fit notes |
|---|---|---|---|---|
| 1 | `carton`, `packing_tape` | Corrugated shipping boxes | "cardboard box PBR", "shipping carton CC0" | 82 × 84 × 78 cm box; a closed box with taped seams. If the carton model already has tape, map `packing_tape` to `null` to hide the kit strips. |
| 1 | `steel_drum` | 200 L steel drum | "oil drum 55 gallon CC0", "steel barrel PBR" | Ø 49 × 98 cm, upright. |
| 1 | `pallet_runner`, `pallet_slat` | EUR/GMA wooden pallet | "wooden pallet CC0", "euro pallet" | The kit builds a pallet from slats; a single pallet mesh can replace `pallet_runner` while `pallet_slat` stays kit. |
| 1 | `rack_upright`, `rack_beam`, `rack_deck` | Selective pallet racking | "pallet rack", "warehouse shelving modular" | Modular pieces work best: upright 340 cm, beam 306 cm, wire deck 298 × 103 cm. |
| 1 | `tote` | Stacking plastic tote | "plastic crate", "storage tote CC0" | 74 × 47 × 57 cm, open top. |
| 2 | `cargo_body`, `tractor_cab`, `tyre`, `wheel_hub` | Box truck at the dock | "box truck", "semi truck low poly CC0" | Moves together on the `Truck` mover. A whole-truck mesh can replace `cargo_body`, with the other ids mapped to the same mesh or left unmapped. |
| 2 | `luminaire_body`, `tube` | High-bay linear LED fitting | "industrial ceiling light", "high bay LED" | 110 × 20 × 10 cm. Real lights stay separate, budgeted point lights. |
| 2 | `extinguisher`, `fire_backplate` | Fire extinguisher station | "fire extinguisher CC0" | Ø 19 × 54 cm cylinder on a 53 × 112 cm board. |
| 2 | `bollard` | Steel safety bollard | "safety bollard", "traffic post" | Ø 18 × 88 cm. |
| 2 | `fan_motor`, `fan_blade` | HVLS ceiling fan | "industrial ceiling fan" | Blades spin on the `Fan0`/`Fan1` movers; keep the hub at the pivot. |
| 2 | `desk`, `monitor_case` | Office desk and monitor | "office desk CC0", "computer monitor" | Mezzanine control room; 160 × 76 cm desk. |
| 3 | `crane_bridge`, `hoist`, `hook` | Overhead bridge crane | "overhead crane", "gantry crane hook" | 3600 cm bridge; ride on `crane_runway`. |
| 3 | `skyline` | Distant industrial buildings | "low poly factory building", "city block background" | Background only, so low detail is fine. |
| 3 | `light_mast`, `yard_light` | Yard floodlight mast | "street light pole", "floodlight" | 490 cm pole. |
| 3 | `vent_spine`, `duct_clamp` | Spiral duct | "HVAC duct round" | Ø 90 cm round duct along X. |

## Do not swap
- The live robot, its table, bins, parts, fence door, guard station and light curtain are runtime actors driven by the
  simulation, not layout props. Swapping them is Phase 8 work.
- `rain_streak` and the floor markings (`walkway`, `lane_dash`, `cell_border`, `floor_joint`) are better left
  as kit geometry or turned into decals.
- `hall_slab`, `yard`, `verge`, walls, roof and trusses are the shell. Swapping them changes the space, which the nav
  and obstacle checks depend on.
