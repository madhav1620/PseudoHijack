# 002 · A single cabin on Windows
Status — Proposed at Gate 1.8

## Context
One aircraft, two aisles and four lighting states share a fixed layout. The reported PC has a 13th-gen i7, RTX 5050 with 8 GB VRAM and 16 GB RAM. [Epic’s UE 5.8 specifications](https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-and-software-specifications-for-unreal-engine?application_version=5.8) recommend 32 GB of system memory. Plan for editor pressure. No engine build or frame capture exists.

## Decision
- Windows x64, UE 5.8.x C++ project. Pin the exact installed hotfix and compiler in 2.1. Start with DX12, Shader Model 6, deferred rendering, 1920 × 1080 output and temporal anti-aliasing at native resolution. Compare TSR at 83% internal scale if GPU bound. Keep text at output resolution.
- World Partition off. One ordinary persistent cabin level. Load sequence, voice and prop bundles per chapter by soft reference. Keep only current and imminent dialogue resident. Do not duplicate the cabin for lighting variants.
- Lumen off for GI and reflections. Hardware ray tracing off. Start with a neutral baked indirect base, reflection captures and a few movable key lights. Keep simulated sunset out of the bake. Blend window light, sky material, cabin strips and exposure between chapters. Use conventional shadow maps. Limit moving shadow casters to relevant faces and props. Confirm the torn cuff, both aisles and the final page stay readable at low settings.
- Nanite off for the baseline. Reuse instanced seat components, conventional LODs, shared material instances and hair cards. Nearby speaking faces get priority. Occlusion and distance reduce background animation work. Never skip simulation that determines witness knowledge or survival.
- Keep Enhanced Input, Gameplay Tags and the UI navigation layer available at setup. Enable StateTree for cabin routine experiments only, with one owner for perception and alert transitions. Defer Motion Matching, strand hair and real-time facial solving pending measured benefit. Use ordinary animation blends and pre-authored facial performances first.

## Alternatives and consequences
Fully dynamic GI could improve dusk transitions. [Epic’s Lumen performance guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine) describes its scalability costs. Compare it only after a packaged baseline. A neutral bake trades automatic bounce changes for deliberate lighting work. Consider Nanite for a measured static geometry bottleneck. A partitioned world adds streaming boundaries inside a single connected encounter without a demonstrated need.

## Proposed acceptance budgets
Use a packaged Development build, then repeat in Shipping. Test on AC power, log hardware, driver, resolution and settings. Capture three 120-second runs covering the busy row 8 crossing, dialogue close-up, lighting transition and standoff. Include a cold launch and three slot restores separately.

| Metric | Baseline target | Stretch |
| --- | --- | --- |
| 1080p frame time, 95th percentile | ≤33.33 ms at medium | ≤16.67 ms |
| GPU / game thread / render thread, each p95 | ≤28 / 16 / 16 ms | ≤14 / 8 / 8 ms |
| Process working set / dedicated GPU use | ≤8 GiB / ≤6 GiB | Hold same ceiling |
| Start or restore to player control | Under 15 seconds each | Hold same ceiling |

Threads overlap. Never add their times. Report p99, worst hitch, paging and sustained frame drops alongside these targets. Check foreground subtitles and the bell under motion. Reduce shadows, reflections and background animation before reducing clue visibility. Profile editor and packaged game separately.

Respect the stated 25 GB project allowance even though the shell reported roughly 49 GiB free on D and 274 GiB on C. In 2.1 check actual launcher, compiler, cache and packaging estimates before installing. Prefer C for tools and cache, D for source. Do not assume the allowance covers an engine installation.
