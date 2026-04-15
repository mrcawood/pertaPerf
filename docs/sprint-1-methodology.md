Sprint 1 methodology note (draft)

Purpose
- Compare two small kernels and a timing methodology on a real Ubuntu x86_64 machine.
- Select a v0 kernel + repetition rule + user-facing metric using observed stability.

What we measure
- Wall-clock time using CLOCK_MONOTONIC_RAW.
- Repeated runs with warmup.
- Each timed run executes enough work to exceed a minimum target duration (adaptive loop count),
  reducing timer quantization and short-run noise.

Modes
- 1core: pinned to a single logical CPU, 1 thread.
- allcore: pinned to one CPU per physical core (SMT siblings excluded), N threads.
- allthread: pinned to all online logical CPUs, N threads.

Raw artifacts
- Per-run CSV row includes kernel, mode, thread count, problem sizes, elapsed seconds, and derived GFLOP/s.

To fill in after data collection
- Stability: distribution of timings per mode (median, IQR, min/max, outliers).
- Sensitivity: how results vary with problem sizes and minimum-duration threshold.
- Recommendation: choose the kernel and repetition rule that gives stable, interpretable results across modes.
