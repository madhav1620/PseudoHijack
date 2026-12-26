# Phase 7.4 · Chapter 1 packaged performance

26 December 2026 · Base ea51b7c with Development-only profiling · [Targets](../adr/002-rendering.md)

## Results

Frame, game thread, render thread, GPU and memory passed baseline and the 60 FPS stretch timing targets on this route. Startup remains a risk. All three restores passed.

| Run | Frames | Mean FPS | 1% low FPS | Median ms | p95 ms | p99 ms | Worst ms | Frames over 33.33 / 50 / 100 ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 26,589 | 221.57 | 104.29 | 4.32 | 6.38 | 7.69 | 104.74 | 2 / 1 / 1 |
| 2 | 25,298 | 210.81 | 93.05 | 4.58 | 6.51 | 7.98 | 54.39 | 4 / 1 / 0 |
| 3 | 22,576 | 188.13 | 73.50 | 5.06 | 7.62 | 9.72 | 103.81 | 7 / 2 / 1 |

| Run | Game p95 ms | Render p95 ms | GPU p95 ms | RAM GiB | VRAM GiB | Launch s | Restore s |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | 3.49 | 6.33 | 4.05 | 1.144 | 0.461 | 14.930 | 0.184 |
| 2 | 3.99 | 6.41 | 4.36 | 1.099 | 0.460 | 4.028 | 0.222 |
| 3 | 4.94 | 7.51 | 5.15 | 1.141 | 0.460 | 3.518 | 0.295 |
| Baseline | ≤16 | ≤16 | ≤28 | ≤8 | ≤6 | <15 | <15 |

- The first process launch on 26 December had only 70 ms of headroom. The earlier post-package launch on 25 December took **28.628 s**, including just 0.388 s for Entry. Its process ended during testimony for an unknown reason before writing frames. Retain its launch result separately. Neither session used a forced OS cache flush. Trace engine startup and disk activity after reboot before declaring the load budget reliable.
- Render thread p95 was highest, with ample headroom. The row 8 approach peaked at 10.15 ms p95 across runs, the opening at 7.27 ms and testimony at 8.63 ms. No sustained drops occurred. All 13 frames over 33.33 ms were isolated. Every run spiked on its first interval and at departure around 44.1 s (34–38 ms). Run 3 also hit 103.81 ms at the question around 82 s. Trace departure and question asset loads before changing visual quality.
- System pages input/s peaked at 227,184 / 158,500 / 149,466. Attribution to this game is unknown. GPU percentiles exclude 0 / 5 / 4 unavailable zero readings. The project occupied about 11.53 GB after packaging.
- Separate 1080p real-time PHOpeningTest passed camera cuts, single bell evidence and return to control. The caption is legible but covers the lower bell in Saved/Profile74/Opening-20261226-203005/Saved/BellInsert65.png. Check recognition with fresh players. Audio quality and human comprehension remain unverified.

## Method and limits

UE 5.8.4 Win64 Development on Windows 11, i7-13645HX, 16 GB RAM, RTX 5050 Laptop 8 GB, NVIDIA 610.74. AC power, DX12 SM6, 1920 × 1080 windowed, Medium across 11 groups, native 100% TAA, uncapped, VSync off. Real-time rendering with scripted input and isolated QA saves. No fixed step or offscreen rendering. These are engine frame intervals, not display scanout measurements.

The same input path visits the pen, phone and coat, triggers the opening, retries at row 10, crosses low to row 8 and holds the question and three witness close-ups before recap. Paused choices are enabled. A test-only four-second dip and recovery of the movable aisle lights at 45–49 seconds simulates the future lighting change. Chapter 4 and Shipping remain future checks.

Frame data stays in memory through the first frame boundary after 120 seconds. Percentiles use nearest rank. The 1% low is 1000 divided by mean milliseconds of the slowest 1% rounded up. Thread and GPU timings overlap and can lag. Launch measures from starting the inner packaged executable to first end of frame with the boarding pawn. Restore measures final confirmation of manual slot 3 through the first end of frame with the unlocked restored pawn and verified inventory. Neither measures physical input latency. Process peak working set and dedicated GPU bytes are sampled via Windows, so a brief VRAM peak may escape sampling. Pages read per second are system-wide and include mapped files.

## Reproduce

Run the normal Development package step in [BuildAndTest](../../Scripts/BuildAndTest.ps1), then run the following in PowerShell from the project root on AC power.

~~~powershell
./Scripts/Benchmark.ps1
# Use the output folder printed by the runner. The following paths reproduce this report.
./Scripts/MeasureProfile.ps1 Saved/Profile74/20261226-202306,Saved/Profile74/20261226-202542
~~~

Raw data stays under ignored Saved/Profile74. Each run has game.log, start.txt, memory.csv and Saved/Frames.csv. A PowerShell argument binding error interrupted the first batch after the successful restore. The corrected runner completed the next two. The analyzer independently checks all three logs and durations.
