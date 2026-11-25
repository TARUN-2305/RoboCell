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
