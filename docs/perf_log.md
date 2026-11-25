# Performance log

| Date | Scene | Settings | Result |
|---|---|---|---|
| 2026-11-25 09:27 | L_Factory_Persistent, Day theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=1 res=888x500 fps=62.0 frame_ms=16.14 p95_ms=20.11 game_ms=9.83 render_ms=12.98 gpu_ms=16.09 core_step_ms=0.0351 frames=900` |
| 2026-11-25 09:27 | L_Factory_Persistent, Night theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=1 res=888x500 fps=63.0 frame_ms=15.88 p95_ms=18.57 game_ms=9.61 render_ms=12.67 gpu_ms=15.83 core_step_ms=0.0327 frames=900` |
| 2026-11-25 09:29 | L_Factory_Persistent, Day theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=0 res=1920x1080 fps=21.3 frame_ms=46.90 p95_ms=52.49 game_ms=6.29 render_ms=12.07 gpu_ms=46.86 core_step_ms=0.0033 frames=900` |
| 2026-11-25 09:30 | L_Factory_Persistent, Night theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=0 res=1920x1080 fps=21.3 frame_ms=47.03 p95_ms=52.40 game_ms=6.23 render_ms=12.17 gpu_ms=46.98 core_step_ms=0.0092 frames=900` |
| 2026-11-25 09:40 | L_Factory_Persistent, Day theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=1 res=1920x1080 fps=75.9 frame_ms=13.17 p95_ms=16.27 game_ms=7.25 render_ms=12.54 gpu_ms=13.00 core_step_ms=0.0037 frames=900` |
| 2026-11-25 09:40 | L_Factory_Persistent, Night theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=1 res=1920x1080 fps=69.8 frame_ms=14.33 p95_ms=18.81 game_ms=8.20 render_ms=13.99 gpu_ms=14.03 core_step_ms=0.0783 frames=900` |
| 2026-11-25 09:45 | L_Factory_Persistent, Day theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=1 res=1920x1080 fps=76.1 frame_ms=13.13 p95_ms=15.90 game_ms=6.96 render_ms=11.95 gpu_ms=13.07 core_step_ms=0.0050 frames=900` |

Notes (2026-11-25):
- The two 09:27 rows are invalid. The window was clamped to the 1536x864 desktop (888x500 rendered). perf.ps1 now passes -ForceRes.
- The 09:29/09:30 rows are the true 1080p Low baseline before the fix: 21.3 fps, GPU-bound. ProfileGPU (Saved/Logs/Perf-Profile.log) showed 24.5 ms in CompositeDebugPrimitives (4x MSAA compositing of DrawDebug overlays, depth upsampled to 3840x2160) and 15.8 ms in TSR (960x540 -> 1080p). BasePass plus lighting was about 3 ms.
- From 09:40: FXAA is the project default and Low composites overlays at 1 sample (Config/DefaultScalability.ini). The minimum-tier budget (>= 30 fps at 1080p Low) is met with about 2.3x headroom. The render thread (12 ms) is above the 10 ms Recommended-tier 60 fps sub-budget, which has not been measured on recommended hardware.
| 2026-11-25 10:18 | L_Factory_Persistent, Rain theme, Auto running | D3D11, scalability 0 (Low), 1920x1080 | `ROBOCELL_PERF pass=1 res=1920x1080 fps=79.0 frame_ms=12.65 p95_ms=16.03 game_ms=6.46 render_ms=11.50 gpu_ms=12.60 core_step_ms=0.0060 frames=900` |
- 10:18 Rain row: 79.0 fps at 1080p Low with 160 animated rain streaks. Rain fog and the dimmer sun cost nothing measurable.
