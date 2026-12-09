# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

**Read `AGENTS.md` first.** It holds the mandatory session start/end rituals (read `docs/PROGRESS.md` and the
current phase in `docs/04_ROADMAP_AND_GATES.md`; update PROGRESS/DECISIONS at the end) and the hard rules
(port before improve, never hand-edit `.uasset`/`.umap`, never modify `legacy/`, one phase at a time, pure
logic in `RoboCellCore`, no fake progress). Those rules apply in full; this file only adds orientation.

## What this is
RoboCell: Operator Academy, a UE 5.8.4 (Win64, VS 2022 v143 toolset) port of a legacy OpenGL/freeGLUT robot
workcell teaching simulator. `legacy/` is a git submodule pinned at `9ed27c0…` (`git submodule update --init`).
It is a training simulator, not a validated safety tool. That disclaimer must stay in the README and menus.

## Commands (PowerShell, from repo root; set `UE_ROOT` if the engine is not at `C:\Program Files\Epic Games\UE_5.8`)
- `./Tools/ci_local.ps1`: full gate run: build, validate, factory, smoke, then tests. Run this before claiming anything is done.
- `./Tools/validate.ps1`: docs/09 static checks (`Tools/validate/*.py`, run with the engine's bundled Python). At the moment that is
  `environment.py`, which checks `factory_layout.recipe()` for floating props, Z-fighting, duplicates and unmounted signs.
  Run it after any layout edit.
- `./Tools/build.ps1`: builds `RoboCellEditor Win64 Development` with `-NoHotReload`. **Close the editor first**
  because it holds the DLLs.
- `./Tools/test.ps1`: runs every `RoboCell.*` automation test headless (`-NullRHI`). It fails unless
  `Saved/Automation/<guid>/index.json` shows ≥1 succeeded, 0 failed and 0 not run. Cite that report path as evidence.
- `./Tools/smoke.ps1`: runs `Tools/create_cell.py` as a commandlet to (re)generate `L_TestCell`, `DA_ArmConfig`
  and `NS_ContactBurst`, and `Tools/create_game.py` to write the *Order No. 1* DataAssets from `Tools/game_data.py`, then launches the map with `-game -RoboCellWorldCheck` and `-RoboCellDropCheck`, and
  greps `Saved/Logs/CellWorldCheck.log` / `CellChaosCheck.log` for exact `ROBOCELL_*_CHECK …` lines.
- `./Tools/factory.ps1`: regenerates the Phase 6 factory (`Tools/create_factory.py` + `factory_layout.py` → layout/theme
  data assets, materials, `L_Factory_Persistent` + `SL_*` sublevels). `ci_local.ps1` runs it before smoke; smoke then runs
  `-RoboCellFactoryCheck` on the factory map (`Saved/Logs/FactoryCheck.log`), then `-OrderNo1 -RoboCellWorkshopCheck` and
  `-RoboCellKeeperCheck` (the walking keeper against walls, door, fence, gate, bench, desk, cot, the packing line and the post terminal; `KeeperCheck.log`).
- `./Tools/characters.ps1`: copies the UE5 mannequin (keeper body and animation) from the engine templates into
  `Content/Characters/Mannequins`. `ci_local.ps1` runs it after the build; the keeper logs an error without it.
- `./Tools/perf.ps1 [-Theme Day|Night|Rain]`: 1920×1080 Low frame timing on the factory (`-RoboCellPerf`, `-ForceRes`),
  appends to `docs/perf_log.md`. It restores `Saved/Config/WindowsEditor/GameUserSettings.ini`, because `scalability 0` persists.
- `./Tools/play.ps1 [-Game]`: playable windowed game. With no flag it opens `L_TestCell`; `-Game` opens the *Order No. 1* grab prototype
  (factory map, `-OrderNo1 -Theme=Night`). Controls are in README.md.
- `./Tools/shots.ps1 [-Lab|-Motion|-Factory|-Game] [-Camera <mark>]`: real-RHI D3D11 review screenshots into `docs/reviews/GATE-0N/`
  (`-Game` → GATE-07 marks; `-Pilot=<steps>` or `-PilotTo=<night>:<Morning|Shift|Evening>` runs the scripted player to a
  moment, `-GhostAt=`/`-RitualAt=` pin the ghost and the morning ritual, `-ClockTo=<hour>` runs the night on to that time
  with no inputs, `-ReadMail=<n>` opens the post on letter n, `-LinesRun` wakes and runs every arm line, `-PilotTeach` lets the scripted player use the teach pendant and
  `-PilotThen=<steps>` runs it on after `-PilotTo=`, `-Names=<badge>,<arm>` sets the names, `-ShowNaming=1|2` (with `-NameDraft=`) holds a naming card up, `-ShowCards` keeps story
  cards on screen, `-NoHud` hides the HUD, `-Walk=x,y,yaw[,pitch[,boom]]` stands the keeper on foot there instead of at the
  desk, `-Top` uses the overhead view, `-SkyAt=<hour>` pins the hour the sky, hall clock and HUD show; `-Extra` passes more flags, e.g. the lighting knobs `-LampCd=`, `-HallGlow=`,
  `-FillScale=`).
- `./Tools/package.ps1`: Shipping BuildCookRun into `Dist/`.
- `Tools/legacy_export/export.ps1`: builds the legacy code with MSYS2 g++/freeGLUT and regenerates
  `Content/RoboCell/Tests/golden/classic.json` (the parity fixture). It needs a clean pinned `legacy/`.

Single test or test group (no wrapper; the prefix matches like a filter):
```powershell
& "$env:UE_ROOT\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\RoboCell.uproject" -unattended -NullRHI -nosplash "-ExecCmds=Automation RunTests RoboCell.Core.Classic.IK" "-TestExit=Automation Test Queue Empty" "-ReportExportPath=$PWD\Saved\Automation\single"
```
Test namespaces: `RoboCell.Core.Classic.*` (the 28 original legacy checks), `RoboCell.Core.Enhanced.*`,
`RoboCell.Parity.*` (golden fixtures, mini-map counters), `RoboCell.Core.Game.*` (Order No. 1 grip model, workshop, day cycle, saves, the teach pendant, pilot playthrough of nights 1–3, and the 20-night pacing simulation; `-WritePacing` writes docs/pacing.md), and `RoboCell.Sim.*` (runtime/PIE, e.g.
`RoboCell.Sim.WorkcellPIE` in the editor module). `-WriteFSM` makes the fault test regenerate `docs/fsm.md`.

## Architecture

**Three modules:** `RoboCell → RoboCellCore`, `RoboCellEditor → RoboCell`. `RoboCellCore` depends only on `Core` and
`Json`.

**RoboCellCore is the legacy program ported almost verbatim** (namespace `RoboCell`, legacy-style lowercase free
functions and plain structs). `RoboCell/App.h` is the entire simulation state in one `App` struct (arm, parts,
bins, operator, safety guards, traffic, conveyor, FSM, settings, teach). `RoboCell/Simulation.h` exposes the
step functions (`updateSimulation(App&, dt)`, `commandIK`, `tryApplyAngles`, `resetWorld`, collision queries).
Enhanced features (motion profiles, swept/self collision, safety interlocks, conveyor, faults, physical grasp,
energy) are additional fields and toggles on the same `App`. Classic behaviour must remain the default and
selectable. Core automation tests live next to the code in `RoboCellCore/Private/*Tests.cpp` and run against
`App` directly.

**Frames:** Core uses the legacy GL frame (right-handed, Y-up, 1 unit = 50 cm). `RoboCell/Frames.h` is the single
adapter to UE (left-handed, Z-up, cm). Use `CellPosition()` / `CorePosition()` from `RoboCellSimSubsystem.h`
and never convert ad hoc.

**Runtime flow (module `RoboCell`):**
- `URoboCellSimSubsystem` (tickable world subsystem) owns the one `RoboCell::App`. It steps it at a fixed 60 Hz
  through an accumulator and applies queued `FCellCommand{ECellAction, Value, Target}`. Presentation code reads
  `State()` and mutates only via `Queue()`. Adding a new user-facing feature usually means a new `ECellAction`
  plus a case in `Apply()`.
- **Replay determinism depends on this.** `URoboCellReplaySubsystem` snapshots `App` and records every command applied
  in `Advance()` and every `ObserveDrop()`, indexed by fixed step. Any new path that mutates `WorldState` outside
  `Apply()`/`ObserveDrop()` breaks `ROBOCELL_REPLAY_CHECK`. Add any new replay-relevant state to `stateHash()`
  (`RoboCellCore/Private/RoboCell/StateHash.cpp`).
- `ARoboCellArm` poses the visual mesh chain from Core state. `RoboCellPartPhysics.cpp` handles Chaos drops
  and reports back through `ObserveDrop`. `RoboCellLabHUD` draws the Lab overlay.
- `RoboCellGameMode.cpp` maps input to commands and parses the command-line flags used by scripts (`-Lab`,
  `-Auto`, `-Sim=`, `-Cam=`, `-RoboCellShot=`, `-RoboCellWorldCheck`, `-RoboCellDropCheck`, feature flags such
  as `-Feed`/`-Traffic`/`-PhysicalGrasp`). The headless world checks live here and print the `ROBOCELL_*_CHECK`
  lines that `smoke.ps1` asserts. When a check's output format changes, update `smoke.ps1` to match.
- Tunables are `UPROPERTY(Config)` on the subsystem and player controller, set in `Config/DefaultGame.ini`.
  Arm joint limits come from the `DA_ArmConfig` DataAsset (`ArmConfigAsset`).

**The game (*Order No. 1*, docs/12):** `RoboCellCore/Public/RoboCell/game/` holds the toy and tool catalogue with the
grip-quality model (`Toys.h`), claw mode, hopper, orders, coins and upgrades (`Workshop.h`, state in `App::claw` and
`App::workshop`, stepped from `updateSimulation`, hashed for replays), the day cycle and story beats (`Day.h`: morning
ritual → shift → evening receipt; beats fire on DayStart/FirstCoin/OrderPacked/DayEnd), the contact model (`Contact.h`:
box and disc footprints for toys, the box, the table and the claw; the claw slides or rests, released toys slide off
or stack), and a scripted player (`Pilot.h`). A 24-hour clock (`ClockPlan` in the game data, `DayCycle::minutes`) runs the night: wake 18:30, the shift
20:00–04:00 by itself, sleep (NextPhase in the evening) to the next wake; `ARoboCellSky` lights the sky from it. The lorry (`ClockPlan::lorry`) brings the night's orders and M.'s notes as letters (`Workshop::post`, read with `ECellAction::ReadMail`), and takes the boxes waiting at the dock (`dockBoxes`); `ARoboCellDock` drives it, the gate, the dock door, the belts and the post terminal from Core. The hall's arm lines (`ARoboCellLines`) wake when a story beat's world change names them (`line_east`, `line_west`, `line_south`) and run through the shift; the countryside past the fence is `out_*` props. The teach pendant (`game/Pendant.h`, night 3) records claw poses and plays them back through `ECellAction::Pendant`; the keeper names the badge and the arm (`ECellAction::Name`). The claw's feel is game data (`DA_Claw`). Saves (`game/Save.h`, versioned JSON by id, with migration) load at start through `ECellAction::LoadProgress` and are written by `URoboCellSimSubsystem` as progress changes, to `Saved/SaveGames/OrderNo1.json`; checks, shots and the pilot never touch it (`-SaveSlot=`, `-NoSave`, `-NewGame`). The pilot drives Core tests, the `-RoboCellWorkshopCheck` smoke run (night 1 to its receipt, then night 2)
and review shots through the same commands a player sends (`ECellAction::Workshop/Claw/ClawGrip/Tool/Buy/NextPhase`).
While claw mode is on, `Apply` refuses Classic motion actions. Toys are `Part`s with `kind >= 0` (−1 is the
Sierpinski part, which stays in the Lab/Classic).

**Game data:** `Tools/game_data.py` is the one authoring source (toys, tools, economy, days, story beats with their text).
`Tools/create_game.py` writes it into `/Game/RoboCell/Data/Game` (`DA_OrderNo1` indexes `UToyDefinition`,
`UToolDefinition`, `UEconomyAsset`, `UDayDefinition`, `UStoryBeatAsset`; classes in `GameDataAssets.h`); the subsystem
loads it with `UOrderNo1Data::Build` and calls `configureGame` before `startWorkshop`. Core's `defaultGameData()` mirrors
the numbers for headless tests, and `RoboCell.Sim.GameData` fails on any drift, so change both together.
Story text lives only in the DataAssets (FText). The arm actor pins M.'s notes on the station board, runs the work lamp
and the dock/truck (`ARoboCellEnvironment::HoldMotion`); the controller runs the ritual camera, cards and receipt.

`docs/03_ARCHITECTURE.md` lists the *target* class set (score/shift/progress subsystems, environment, etc.),
and many of those classes do not exist yet. Check `Source/` before assuming a class exists.

**Content is generated, never hand-edited.** `Content/RoboCell/` comes from `Tools/create_cell.py` (test cell,
DataAsset, Niagara, ghost material) and `Tools/create_factory.py` (factory). `ARoboCellEnvironment` instances the
layout's prop batches at runtime, registers its obstacle boxes (tag `RoboCell.Obstacle`) and animates movers; themes
(`UEnvironmentThemeAsset`, chosen with `-Theme=`) drive sun/fill/fog/practical lights in `ARoboCellGameMode::StartPlay`. Change the script and re-run `smoke.ps1`. The golden fixtures in
`Content/RoboCell/Tests/golden/` come from the legacy exporter.

## Docs to consult
`docs/02_PORT_MAP_AND_AUDIT.md` + `PARITY.md` (legacy→UE mapping and the 28 checks), `docs/05` (Enhanced simulation
specs), `docs/09` (testing/smoke), `docs/research_notes.md` (verified UE 5.8 API findings, so add to it rather
than guess), `docs/DECISIONS.md`, `docs/BACKLOG.md` (out-of-phase ideas), `docs/ASSET_LEDGER.md`, and
`docs/reviews/GATE-NN.md` (gate evidence and screenshots). Work happens on `phase/NN-name` branches, with a tag
`gate-NN` added once a gate passes.
