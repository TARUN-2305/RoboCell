# 09: TESTING, QA, VISUAL VERIFICATION, CI

## Test pyramid
1. **Core unit tests** (fast, pure): math, adapter, FK, IK (round-trip ≥ 300 poses, both elbows, unreachable), smoothstep/profiles, Bresenham/DDA (8 octants + textbook case), midpoint circle symmetry, flood/boundary/scan-line fills, CS vs LB agreement, Sutherland–Hodgman corner case, window→viewport, capsule–AABB, force smoothing, FSM transitions, scoring rules, combo edge cases, shift/achievement evaluators, save-game migration, replay determinism.
2. **Golden parity tests**: compare against `Content/RoboCell/Tests/golden/*.json` exported from legacy (docs/02-C).
3. **Integration tests** (headless world, `L_TestCell`): autonomous 9/9 sort; safety halt/resume; blocked collision; E-stop reset procedure; light-curtain/door interlock; conveyor feed; incident responses; obstacle registry; prop swap; save round-trip.
4. **Smoke test** (`Tools/smoke.ps1`): launch with `-RoboCellSmoke` → runs Academy 1 + Shift 1 with a **bot** at accelerated time, writes a save, exits 0/1. Run on the packaged build too.
5. **Soak test**: 30 min Auto mode with incidents on; assert no crash, bounded memory growth, no Error logs.
6. **Static checks** (scripts in `Tools/validate/`): naming conventions, missing references, unlicensed assets (ledger vs content), hard-coded UI strings, duplicate input bindings, texture budget, environment prop overlaps/floating props.

Naming: Automation specs under `RoboCell.Core.*`, `RoboCell.Parity.*`, `RoboCell.Sim.*`, `RoboCell.Game.*`, `RoboCell.Env.*`, `RoboCell.UI.*`.
Maintain `PARITY.md` (legacy test → UE spec → status).

## Visual verification protocol (Codex cannot see the editor)
- Implement `-RoboCellShot=<name>` (+ `-Cam=<mark>`, `-Theme=<Day|Night|Rain>`, `-Res=1920x1080`, optional `-Sim=<seconds>`, `-Auto`, `-OperatorIn`, `-ManualHit`, `-PickView`, `-Bounds`, `-Stereo`) in `URoboCellGameInstance`, mirroring the legacy `--shot` flags. It loads the map, advances the sim deterministically, waits for streaming/shader compile, captures, and quits.
- Use a real RHI (not `-NullRHI`) for screenshots: e.g. `UnrealEditor.exe <proj> <map> -game -windowed -ResX=1920 -ResY=1080 -RoboCellShot=...`. Allow shader compile to finish first.
- `Tools/shots.ps1` renders the 8 mandatory marks + the Gate checklists into `docs/reviews/GATE-NN/`.
- After rendering, **open and inspect** each image (if your tooling can view images). Write findings in the review file: what looks wrong → fix → re-shoot. Typical checks: black/overexposed frames, missing materials (checkerboard), z-fighting, floating props, text unreadable, HUD overlapping, cell not the focus.
- If image viewing is impossible, fall back to **programmatic image checks**: luminance histogram bounds (not black/white), edge-density > threshold, difference-from-previous-run tolerance, and say so in PROGRESS.

## Defect protocol
Reproduce → add failing test → fix → test green → note in CHANGELOG if user-visible. Never "fix" by loosening a tolerance or deleting a test; any tolerance change needs a DECISIONS entry with reasoning.

## Local CI (`Tools/ci_local.ps1`)
build (Development Editor) → unit/golden/integration tests → validators → smoke → (optional, nightly) soak → package → smoke packaged. Exit non-zero on any failure; write `Saved/CI/report.md`. If the user later wants hosted CI, note UE needs a self-hosted runner with the engine installed.

## Test-data & determinism rules
Seeds explicit; no real time or global randomness in Core; golden files regenerated only by `Tools/legacy_export` (never hand-edited).

## Exit criteria for release candidate
All tests green; smoke (editor + packaged) green; soak green; validators clean; no Error-level logs; known issues documented honestly.
