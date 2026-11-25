# 04: ROADMAP & GATES

Work phases in order. Each phase: tasks → deliverables → **gate checklist**. A gate passes only with evidence
recorded in `docs/PROGRESS.md` (command output, test counts, screenshot paths). Branch `phase/NN-name`, tag `gate-NN`.
Review gates (★) also write `docs/reviews/GATE-NN.md` (screenshots + "what to look at" list) and then continue
automatically unless blocked.

## Phase 0: Recon & toolchain (no gameplay code)
Tasks: detect UE install/version, VS, Windows SDK, Git(+LFS), GPU/RAM, repo-path length; read all legacy source/tests;
try building and running legacy tests; write `AUDIT_REPORT.md`, `research_notes.md` (UE 5.8 APIs to be used:
Enhanced Input, CommonUI, ProceduralMesh/DynamicMesh, Automation Spec, Niagara, MetaSounds, SaveGame, commandline
screenshots, Python editor scripting); decide `LegacyUnitToCm`; fix wrong assumptions in docs.
**Gate 00:** AUDIT_REPORT lists every legacy file → UE destination; toolchain table complete; golden-fixture plan confirmed.

## Phase 1: Project skeleton & pipeline
Tasks: create `.uproject` + 3 modules; `.gitignore/.gitattributes` (+LFS); scripts `build/test/smoke/package`;
a trivial passing automation test; empty `L_TestCell`; README stub; CI-local script (`Tools/ci_local.ps1`).
**Gate 01:** fresh clone → `Tools/build.ps1` succeeds → `Tools/test.ps1` reports ≥1 passing test → editor opens `L_TestCell` headless script run succeeds.

## Phase 2: Core port with proven parity
Tasks: port math, frames adapter, FK, IK, smoothstep motion, collision, force, raster, clipping, FSM into `RoboCellCore`;
build `legacy_export` and golden fixtures (docs/02-C); port all 28 checks as `RoboCell.Core.*` specs; add adapter tests.
**Gate 02:** all ported specs green; golden comparison green; `PARITY.md` table (legacy test → UE spec → status) is 100% filled.

## Phase 3: The arm in the world ★
Tasks: `ARoboCellArm` from basic-shape/procedural meshes (cylinder base, box links, joint spheres, two-finger gripper
with animated fingers); Sierpinski part meshes cached per depth; table; coloured bins; `URoboCellSimSubsystem` with
fixed step; Manual / IK / Auto modes; grasp attach/release, drop physics, bin triggers; click-to-target IK with
"Target unreachable" feedback; collision gating + red links; 3 cameras; Enhanced Input mapping (docs/08).
**Gate 03:** headless autonomous run sorts 9/9 parts (automated test); screenshots (orbit/top/gripper) in `docs/reviews/GATE-03`; manual & IK modes covered by tests; no sim logic in Actors.

## Phase 4: Safety, operator, Lab overlays
Tasks: safety zone (classic single-tier first, parity), operator (NPC patrol + walk-in via keys), halt/resume, beep, flashing
zone; force bar; teach mode (record/play/clear, persist to JSON); Lab panel: matrices (3×3 and 4×4), mini-map with
Bresenham/DDA, midpoint rings, fills, clipping algorithm switch + in/cut/out counter, window zoom/pan; depth/wireframe/back-face/
pick-ID visualisations; render-cost demo (actors vs ISM, 225-pyramid stress).
**Gate 04:** all legacy README "demo steps" (§5 of legacy README) reproducible in UE; operator-in halts arm test; mini-map clip counters match legacy fixtures.

## Phase 5: Simulation improvements (docs/05)
Tasks: everything in docs/05 in its priority order; Classic toggle retains legacy behaviour exactly.
**Gate 05:** parity suite still green in Classic mode; new tests for every improvement; no regressions in the 9/9 run (time may change in Enhanced mode, but must stay ≤ 1.5× classic).

## Phase 6: Environment ★
Tasks: build the factory per docs/06 via `ARoboCellEnvironment` + Python/commandlet level builder; materials, decals, lighting,
dynamic props, exterior, audio zones, themes (Day/Night/Rain); obstacle registry; nav mesh; screenshot camera marks.
**Gate 06:** 8 mandated camera marks rendered and reviewed; env obstacles block the arm in tests; performance budget (docs/10) met on the target machine.

## Phase 7: Game layer (docs/12, *Order No. 1*)
Tasks:
- the grab prototype first: claw mode, toys, grip quality and slip reasons, hopper, order box, coins;
- Core grip and economy rules with tests; tools and the tool stand; orders and the day cycle;
- the teach pendant front end; days 1–3 with the first story beats (Order No. 1 on the board, the Program 001 ghost, M.'s notes);
- save/load with migration; script-generated DataAssets for toys, tools, economy and story beats;
- a headless economy and pacing simulation.

**Gate 07:**
- the user has reviewed and accepted the grab prototype;
- days 1–3 are playable;
- the economy simulation is within the docs/12 §11 pacing targets;
- grip and economy tests pass (≥ 40);
- save round-trip and migration tests pass;
- the smoke bot plays day 1 (grab, pack, buy, save, reload);
- all data lives in DataAssets.

## Phase 8: UI/UX, audio, VFX polish ★ then Hardening
Tasks: days 4–20, Acts II–III and the Order No. 1 ending (docs/12 §13); all screens in docs/08; settings (graphics/audio/accessibility/rebinding); Niagara/MetaSounds; juice; 30-min soak run;
perf pass; packaging; README/CHANGELOG/KNOWN_ISSUES/CREDITS; licence ledger audit; final report.
**Gate 08 (release candidate):** packaged build passes `Tools/smoke.ps1`; soak test passes; no Error-level log lines in smoke; all R1–R9 mapped to evidence in the final report.

## Phase 9: Stretch (only after gate-08)
OpenXR VR cell walk-through + teleoperation; gamepad haptics polish; optional online leaderboards (needs user decision);
custom order/level editor; UE MCP editor integration experiments (UE 5.8 ships an experimental MCP plugin; verify before use);
additional cell themes; localisation passes; photo mode.

## Standing rules for every phase
- Update `docs/PROGRESS.md` + `docs/DECISIONS.md`. Anything out of scope → `docs/BACKLOG.md`.
- Commit often; never leave `main` red; merge phase branches only at a passed gate.
