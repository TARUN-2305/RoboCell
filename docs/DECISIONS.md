# DECISIONS LOG
Format: `YYYY-MM-DD | Context | Options considered | Decision | Reason | Revisit if`

| Date | Context | Options | Decision | Reason | Revisit if |
|---|---|---|---|---|---|
| (seed) | Engine version | 5.8 vs older | 5.8 (latest; last major UE5) unless Phase 0 finds a different install | Matches user toolchain | Install differs |
| (seed) | Simulation core | UE types vs own Core types | Own pure Core + adapter | Bit-level parity & testability | Perf issue |
| (seed) | VCS | Git+LFS vs Lore | Git+LFS | Mature tooling | User asks for Lore |
| 2026-11-22 | Source provenance | Plain copy or pinned submodule | Pin upstream as a submodule and record its hash in the audit | Preserves read-only legacy tree including metadata | New upstream revision |
| 2026-11-22 | Classic precision, joint limits and flexible IK | Pack assumptions or source | Keep float math, original limits, alternate elbow retries, DONE and all CLI flags | Original tests and implementation define parity | Enhanced mode only |
| 2026-11-22 | Scale and graphics targets | 50 or 100 cm/unit, Low or High | 50 cm/unit, 1080p Low 30 fps on this iGPU, ≤8 shadowed lights on High | 220 cm reach, 450 cm table and integrated graphics | Profile measurements |
| 2026-11-22 | Credits and licence | Infer names/consent or leave open | Record Tejasvi and team of two. Await second name and licence choice | One git author and unnamed team roles | Author confirmation |
| 2026-11-22 | Win64 toolchain | VS IDE or standalone Build Tools | Install Build Tools and NetFx 4.8.1 Developer Pack | Epic UBT compiled all three modules with the standalone tools | Toolchain changes |
| 2026-11-22 | Classic drop and bins | Chaos or fixed-step reference motion | Keep reference gravity and evaluate matching parts with independent UE overlap volumes | Preserves the nine-part trace and verifies scene placement | Enhanced mode |
| 2026-11-23 | Classic mini-map parity | Reimplement reference output or export the original counters | Compile the pinned HUD in a separate fixture exporter and compare all three counters in Unreal | Covers line and clip algorithms, offsets and scale without changing legacy sources | Changes to the legacy revision |
| 2026-11-23 | Enhanced IK elbow selection | Rank all pitches together or keep the reference approach order | Find the lowest-travel collision-free elbow for the first viable pitch | Maintains the downward grasp approach for sorting and preserves manual selection | Tasks requiring different tool orientations |
