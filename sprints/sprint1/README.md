Sprint 1: prototype kernels + timing methodology

Goal
- Build and run small compute kernels on a real Ubuntu x86_64 machine.
- Compare repeatability/stability across:
  - 1 core
  - all-core (physical cores)
  - all-thread (logical CPUs)
- Emit raw measurement artifacts (CSV) for later analysis.

Build
From the repo root:

  make sprint1

This produces:
- build/sprint1/bench_sprint1

Run
Examples:

  ./build/sprint1/bench_sprint1 --kernel fma --mode 1core --warmup 5 --repeats 30 --seconds 0.15
  ./build/sprint1/bench_sprint1 --kernel fma --mode allcore --warmup 5 --repeats 30 --seconds 0.15
  ./build/sprint1/bench_sprint1 --kernel fma --mode allthread --warmup 5 --repeats 30 --seconds 0.15

  ./build/sprint1/bench_sprint1 --kernel bmm --mode allcore --warmup 3 --repeats 15 --m 1024 --n 1024 --k 1024 --block 64

Output
Each run writes a CSV to:
- sprints/sprint1/results/

Notes
- This is intentionally not a full benchmark engine.
- No external math libraries are used.
