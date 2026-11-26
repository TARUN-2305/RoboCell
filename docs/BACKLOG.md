# BACKLOG (out-of-phase ideas land here, not in code)

## From Phase 5 (2026-11-25)
- Phase 7 menus should link to the two playable program puzzles introduced in the Phase 5 Lab.
- Shipping builds compile out DrawDebug*, which removes the safety-zone rings, light curtain, grasp cone and bounds overlays. Replace them with mesh or Niagara visuals in Phase 8.
- Assets loaded only by path (DA_ArmConfig, M_Ghost, NS_ContactBurst) must be cooked. Add them to DirectoriesToAlwaysCook or reference them from a map before packaging.
- Replay file export/import and the ghost-arm race from docs/07 (Phase 7) can use URoboCellReplaySubsystem's snapshot + input stream.

## From Phase 6 (2026-11-25)
- Move the Core safety devices into the generated fence line. The door frame visual sits at UE (75,-240), about 1 m inside the south fence. The guard-station panel at x=-100 blocks the north corridor. With the belt overhang, the strip east of the station is a separate navmesh island the operator cannot reach. Positions should come from the layout when a factory is present, and GATE-05 shots should be re-checked afterwards.
- Recommended tier: TSR plus a render-thread budget check (12 ms measured against the 10 ms 60 fps sub-budget) once settings exist.
- The other docs/09 static checks are still missing from Tools/validate/: asset ledger against content, naming conventions, missing references, hard-coded UI strings, duplicate input bindings and texture budget. The ledger check matters as soon as a Tier B pack is imported.
- Tools/validate/environment.py checks only recipe props. It cannot see the runtime cell (table, belt, Core safety devices), so the feed chute has its own post rather than a bracket on the belt. A runtime bounds check in the factory smoke would cover those.
- The validator does not flag solid-into-solid interpenetration (for example a duct passing through a beam). Clashes found so far were fixed by hand: the cable trays and ducts were shortened to clear the crane runways.

## From Phase 7 grab prototype (2026-11-25)
- **Movement size control** (the user's idea from play-test 1, parked by request). The scroll wheel would set the claw's step or speed (the wheel zooms today), as a precision dial for lining up. An alternative is a hold-to-speed-up ramp: a tap nudges about 1 cm, and holding reaches full speed. Today a full-speed tap moves about 7 cm and a Shift tap about 2 cm. Decide after the user's next play with Shift.
- Hopper pile physics: toys are laid flat by a seeded spread; docs/12 wants a claw-machine pile. Needs Chaos settling reported back through an Observe* call (like ObserveDrop) to keep replays exact.
- Toy and tool catalogue, economy and upgrade costs are Core defaults (`defaultToyCatalog`, `Workshop::upgrades`); generate `UToyDefinition`/`UToolDefinition`/`UEconomyAsset` DataAssets from a script (Gate 07 requires data in DataAssets).
- Tool-change stand with its ~4 s cost (docs/12 §10); soft fingers, wide jaws and magnet tools; the paint bench.
- Toys stack in the box by overlap only (no stacking heights); a toy dropped on another toy on the table interpenetrates.
- Juice and audio: servo whine, squeak, completion ding, box flaps folding and stamping (Phase 8 with MetaSounds).
- The teach pendant front end (day 3) and the economy pacing simulation over 20 days. The day cycle for nights 1–3 is built.
- Naming the arm and the keeper's badge on night 1 (docs/12 §5, §13.4); the ending needs the badge name. Comes with save/load.
- The radio that turns on at the first coin (docs/12 §14) needs audio (Phase 8, MetaSounds); M.'s first-coin note does not mention it.
- The hall waking row by row (zone C lights, days 2–14) needs light groups in the factory layout.
- The evening truck drives in the dark at night; a tail-light or dock lamp would make it readable from the cell.
- Story text uses FText in DataAssets (gatherable for localisation); real String Tables if the localisation pass needs them.
- Program 001 ghost runs on real time and plays the same opening every launch; per-act lengths come with the story-beat table.
- Duck and bear solids (day 4, day 10): Core heights (.30, .42) are lower than the meshes (about .35, .48), the bear's arms reach past its half width, and the duck (half length .22) is longer than the hopper grid's gap, so open fingers may land on a neighbour. Check with the pacing simulation before those days are playable.
- The claw cannot pass within minReach of the arm's base; pushed straight at it, it pins and slides slowly round. The pilot routes round; a person might like the claw to slide round the base by itself.
- Lighting for other themes in the game (Day, Rain) has not been tuned; only Night is played.
