# 10: PERFORMANCE & PACKAGING

## Targets (finalise in Phase 0 from the user's actual GPU/RAM; record in AUDIT_REPORT)
| Tier | Hardware class | Target |
|---|---|---|
| Recommended | Mid-range dedicated GPU (RTX 3060-class) | 1080p, 60 fps, "High" scalability, Lumen on |
| Minimum | Older GTX/iGPU-class | 1080p, 30-45 fps, "Low" scalability (reduced Lumen/shadows, fewer lights, lower res scale) |
Sim step budget: **< 1 ms** per 60 Hz tick for the full Core update (arm + collision + safety + score).
Frame budget at 60 fps = 16.6 ms: game thread ≤ 8 ms, render thread ≤ 10 ms, GPU ≤ 14 ms.
Memory: RAM ≤ 6 GB, VRAM ≤ 4 GB at Recommended. Package size target ≤ 3 GB (state actual).
Load: main menu → shift ≤ 15 s on SSD.

## Rules
- Instancing for all repeated props; merge static clutter; LODs for non-Nanite meshes; distance culling on far zones.
- No per-actor Tick for static props; timers/events only. Pool Niagara and audio components.
- Budget dynamic shadow-casting lights (state N in AUDIT_REPORT, e.g. ≤ 8 per view on High).
- Sierpinski meshes cached per depth; depth 4 only when requested (256 tetrahedra per part); stress test uses ISM.
- Mini-map raster writes to a small texture (e.g. 512²) updated at ≤ 30 Hz, only when dirty.
- Provide scalability presets (Low/Med/High/Epic) + resolution scale + frame-rate cap + VSync in Settings; auto-detect on first run (benchmark).

## Profiling workflow (record numbers in PROGRESS)
`stat unit`, `stat fps`, `stat gpu`, `stat scenerendering`, `stat game`; Unreal Insights traces for the soak test; compare before/after for every perf change. Keep `docs/perf_log.md` (date, scene, settings, numbers).

## Packaging
- Config: Win64, Development for QA, **Shipping** for the release candidate (verify cooked maps list, default maps, game name/icon/splash).
- Command (via `Tools/package.ps1`; verify flags for the installed version): `RunUAT BuildCookRun -project=... -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory=Dist`.
- Output: `Dist/RoboCell-<version>-Win64.zip` with README.txt (controls, requirements, safety disclaimer, credits).
- Versioning: SemVer in `Config/DefaultGame.ini` + `CHANGELOG.md`; build number from git describe.
- Post-package: run `Tools/smoke.ps1 -Packaged`; verify first-launch (no saved settings), second-launch (with save), missing-audio-device, windowed/fullscreen switch, resolution change, alt-tab, and gamepad hot-plug.
- Crash handling: enable crash reporter off by default; log files to `%LOCALAPPDATA%/RoboCell/Saved/Logs`; "Open logs folder" button in Settings.
- Prerequisites: confirm the packaged build doesn't need a separate VC++ runtime installer, or ship/document it.

## Release checklist
- [ ] Clean-clone build + test + package reproducible from scripts only
- [ ] Gate-08 smoke/soak green on packaged build
- [ ] Licence ledger complete; CREDITS.md includes the original team and engine notices
- [ ] README (install, controls, modes, troubleshooting), CHANGELOG, KNOWN_ISSUES
- [ ] Final report mapping R1-R9 to evidence
