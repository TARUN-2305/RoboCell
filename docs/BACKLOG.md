# BACKLOG (out-of-phase ideas land here, not in code)

## From Phase 5 (2026-11-25)
- Phase 7 menus should link to the two playable program puzzles introduced in the Phase 5 Lab.
- Shipping builds compile out DrawDebug*, which removes the safety-zone rings, light curtain, grasp cone and bounds overlays. Replace them with mesh or Niagara visuals in Phase 8.
- Assets loaded only by path (DA_ArmConfig, M_Ghost, NS_ContactBurst) must be cooked. Add them to DirectoriesToAlwaysCook or reference them from a map before packaging.
- Replay file export/import and the ghost-arm race from docs/07 (Phase 7) can use URoboCellReplaySubsystem's snapshot + input stream.
