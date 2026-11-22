# AGENTS.md: RoboCell UE (read this first, every session)

You are building **RoboCell: Operator Academy**, an Unreal Engine 5 port and gamified upgrade of the legacy
OpenGL/freeGLUT project kept read-only in `legacy/`. All specs live in `docs/`.

## Session start ritual (mandatory, every session)
1. Read this file.
2. Read `docs/PROGRESS.md` (where we are, what is blocked, next steps).
3. Read the current phase in `docs/04_ROADMAP_AND_GATES.md`.
4. Read whichever of `docs/01`–`docs/11` the task touches. Do not rely on memory of them.

## Session end ritual (mandatory)
Update `docs/PROGRESS.md`: done / evidence (command output, screenshot paths) / blocked / next 3 steps.
Log any judgement call in `docs/DECISIONS.md` (date, context, options, choice, reason).

## Hard rules
1. **Port before you improve.** The legacy code and its tests define correct behaviour. Prove parity
   (docs/02) before changing any behaviour. "Classic" behaviour stays selectable after improvements.
2. **Never hand-edit binary assets** (`.uasset`, `.umap`). Create everything through C++, Python editor
   scripts (`Tools/`), or commandlets so the whole project is reproducible from the repo.
3. **Never modify `legacy/`.**
4. **The build stays green at every commit.** If red, fixing it is the only task.
5. **One phase at a time.** Do not start phase N+1 until the phase N gate passes and evidence is recorded.
6. **No fake progress.** No stubs reported as done, no tests that cannot fail, no commented-out failures.
   If something cannot be done, record it under "Blocked" in PROGRESS.md with a fallback and continue.
7. **Pure logic stays pure.** Math, IK, collision, FSM, raster, clipping, scoring rules live in
   `RoboCellCore` (no UObject, no Engine headers beyond CoreMinimal) so they are unit-testable.
8. **Data-driven.** Tunables live in DataAssets / DataTables / `Config/*.ini`, not magic numbers.
9. **Assets and licences.** Only (a) assets we generate, (b) built-in Engine content, or (c) permissively
   licensed assets recorded in `docs/11_ASSETS_LICENSING_VCS.md` ledger. Never invent a licence.
10. **Do not ask questions you can answer** from the repo, docs, or engine headers. If genuinely ambiguous,
    take the documented default, log it in DECISIONS.md, and continue.
11. **Verify engine APIs, don't guess.** UE APIs change between versions. Check the installed engine's
    headers/docs (and web docs if available) before using an API. Note findings in `docs/research_notes.md`.
12. **Small, reviewable commits** on branch `phase/NN-name`; tag `gate-NN` when a gate passes.
13. **Safety disclaimer stays.** This is a training/teaching simulator, not a validated industrial safety tool.
    Keep that notice in the README and the main menu / credits screen.

## Definition of done (every task)
- Compiles with zero new warnings in our modules.
- New logic has automation tests; all existing tests pass.
- Works in PIE and in the headless smoke run (docs/09).
- Docs/PROGRESS updated. Assets follow naming and are in the ledger.

## Commands (Phase 0/1 must verify these on the real machine, then keep this block current)
Set `UE_ROOT` (e.g. `C:\Program Files\Epic Games\UE_5.8`). Windows shown; flags must be checked against the
installed engine version.
```
Build editor : "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" RoboCellEditor Win64 Development -Project="%CD%\RoboCell.uproject" -WaitMutex
Gen VS files : "%UE_ROOT%\Engine\Build\BatchFiles\GenerateProjectFiles.bat" -project="%CD%\RoboCell.uproject" -game
Run tests    : "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\RoboCell.uproject" -ExecCmds="Automation RunTests RoboCell; Quit" -unattended -nopause -nosplash -NullRHI -log
Python script: UnrealEditor-Cmd.exe RoboCell.uproject -ExecutePythonScript="Tools/<script>.py" -unattended -nosplash
Package      : "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%CD%\RoboCell.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="%CD%\Dist"
```
Wrapper scripts live in `Tools/` (`build.ps1`, `test.ps1`, `smoke.ps1`, `package.ps1`) and are what you should run.

## Where things go
`Source/RoboCellCore` pure logic · `Source/RoboCell` gameplay/UI/runtime · `Source/RoboCellEditor` editor tools ·
`Content/RoboCell/...` assets · `Tools/` scripts · `docs/` specs · `legacy/` read-only original.

## Known failure modes. Avoid these
- Editing `.uasset` text/bytes by hand. Don't.
- Running a build while the editor holds the DLLs (Live Coding/hot reload). Always build with the editor closed; use `-NoHotReload`/disable Live Coding in scripted builds.
- Windows long paths: keep the repo path short (e.g. `D:\RoboCell`).
- Committing `Binaries/ Intermediate/ Saved/ DerivedDataCache/`. See `.gitignore` spec in docs/11.
- Coordinate-frame mistakes (GL right-handed Y-up vs UE left-handed Z-up). Use the single adapter in docs/02.
- Unbounded scope. If a task is not in the current phase, put it in `docs/BACKLOG.md` instead.
