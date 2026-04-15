Sprint 1 closure pass: validate `bmm` for v0

This note is evidence-first. It is intended to support a final decision on the v0 compute kernel and fixed default parameters.

## Environment / methodology appendix (auditable facts)

### Hardware summary
- CPU: 13th Gen Intel(R) Core(TM) i5-13600KF
- Sockets: 1
- Physical cores: 14
- Logical CPUs: 20
- SMT: 2 threads/core (hybrid topology; 14 cores / 20 threads)
- NUMA: 1 node

### Compiler + flags
- Compiler: gcc 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.1)
- Flags (Sprint 1 binary):
  - `-O3 -march=native -std=c11 -Wall -Wextra -Wshadow -Wstrict-prototypes -fno-omit-frame-pointer -fopenmp`

### CPU power policy (recorded; not modified)
- Driver: `intel_pstate`
- `scaling_governor`: `powersave`
- `energy_performance_preference`: `balance_performance`

### Affinity / pinning (explicit CPU sets)
The harness sets `sched_setaffinity()` per run and writes the CPU list into the CSV `cpu_ids` field.

- `1core` (threads=1): CPU IDs `[0]`
- `allthread` (threads=20): CPU IDs `[0-19]`
- `allcore` (threads=14): CPU IDs `[0,2,4,6,8,10,12,13,14,15,16,17,18,19]`

Definition of `allcore` on this hybrid CPU:
- We define “physical core count” as the number of unique `(physical_package_id, core_id)` pairs across online CPUs via sysfs.
- We select one representative logical CPU for each unique physical core (the lowest CPU ID observed for that core), then sort the chosen CPU IDs ascending for readability.

### FLOP accounting + timing derivation (bmm)
Per the kernel implementation, for a single blocked matmul iteration (full GEMM of size \(M \times N \times K\)):

- FLOPs per GEMM iteration: \( \text{flops\_per\_iter} = 2 \cdot M \cdot N \cdot K \)
  - (multiply + add per inner product term)
- Timed run uses adaptive inner amplification `iters`:
  - `iters` starts at 1 and doubles until measured elapsed time \( \ge \) `--seconds` (minimum duration threshold).
- Total FLOPs accounted in the CSV:
  - `flops_total = flops_per_iter * iters`
- Derived throughput reported:
  - `gflops = flops_total / seconds / 1e9`

Audit:
- We recomputed `flops_total/seconds/1e9` from the CSV and found max relative error \(4.4 \times 10^{-5}\), consistent with rounding.

## Evidence: bmm problem-size sensitivity (block=64)

Method:
- `--warmup 3 --repeats 10 --seconds 0.30`
- Sizes tested: 1024, 1536, 2048
- Modes: 1core / allcore / allthread
- Raw artifacts: 9 CSVs (one per size×mode), stored in `sprints/sprint1/results/` and containing per-run rows with CPU set and accounting fields.

Summary statistic per group (GFLOP/s; median / IQR / min–max / CV):

### Size 1024 (M=N=K=1024, block=64)
- 1core thr=1: med 12.989 | IQR [12.960, 13.002] | min 12.888 max 13.356 | CV 1.23%
- allcore thr=14: med 78.897 | IQR [77.665, 79.553] | min 76.266 max 79.993 | CV 1.52%
- allthread thr=20: med 110.566 | IQR [108.890,112.336] | min 103.769 max 113.572 | CV 2.80%

### Size 1536 (M=N=K=1536, block=64)
- 1core thr=1: med 13.168 | IQR [13.139, 13.315] | min 13.107 max 13.382 | CV 0.73%
- allcore thr=14: med 90.891 | IQR [87.257, 92.721] | min 83.308 max 94.632 | CV 3.74%
- allthread thr=20: med 108.911 | IQR [107.422,110.235] | min 103.148 max 112.808 | CV 2.12%

### Size 2048 (M=N=K=2048, block=64)
- 1core thr=1: med 11.053 | IQR [11.046, 11.100] | min 11.015 max 11.112 | CV 0.28%
- allcore thr=14: med 84.972 | IQR [83.561, 86.697] | min 82.908 max 88.292 | CV 2.22%
- allthread thr=20: med 99.200 | IQR [97.474,102.402] | min 92.867 max 104.772 | CV 3.55%

Observations:
- Throughput is not monotonic with size; 1536 produced the highest allcore median on this machine in this run set.
- Stability is acceptable across modes; CV ranged ~0.28%–3.74% for these groups.
- The noisiest group here is 1536/allcore (CV 3.74%); likely influenced by hybrid scheduling/boost under the current governor/EPP.

## Evidence: bmm block-size sensitivity (size=1536)

Method:
- `--warmup 3 --repeats 10 --seconds 0.30`
- Fixed size: 1536
- Blocks tested: 32, 64, 128
- Modes: 1core / allcore / allthread
- Raw artifacts: 9 CSVs (one per block×mode)

Summary statistic per group (GFLOP/s; median / IQR / min–max / CV):

### Block 32
- 1core thr=1: med 11.354 | IQR [11.289, 11.586] | min 11.273 max 11.612 | CV 1.26%
- allcore thr=14: med 79.282 | IQR [76.630, 82.152] | min 74.271 max 83.090 | CV 3.81%
- allthread thr=20: med 95.352 | IQR [94.984, 95.933] | min 91.411 max 96.748 | CV 1.48%

### Block 64
- 1core thr=1: med 13.168 | IQR [13.139, 13.315] | min 13.107 max 13.382 | CV 0.73%
- allcore thr=14: med 90.891 | IQR [87.257, 92.721] | min 83.308 max 94.632 | CV 3.74%
- allthread thr=20: med 108.911 | IQR [107.422,110.235] | min 103.148 max 112.808 | CV 2.12%

### Block 128
- 1core thr=1: med 13.338 | IQR [13.273, 13.444] | min 13.180 max 13.468 | CV 0.75%
- allcore thr=14: med 95.336 | IQR [94.397, 96.523] | min 92.102 max 98.530 | CV 2.08%
- allthread thr=20: med 116.771 | IQR [114.745,118.555] | min 111.622 max 127.175 | CV 3.62%

Observations:
- Block size is not brittle: all blocks tested work and produce stable distributions.
- Block=32 is clearly weaker throughput.
- Block=64 vs 128: 128 was faster here, but also shows higher allthread CV (3.62% vs 2.12%); the difference is not huge in absolute stability terms.

Notable anomaly (accounting-related, but not wrong):
- In block=32/allthread and block=128/allcore runs, some timed runs used different `iters` values (4 vs 8) while still meeting `--seconds 0.30`. This is expected with adaptive amplification and small run-to-run timing variation. Because we record `iters` and `flops_total`, accounting remains auditable.

## Decision-quality conclusion

`bmm` remains a reasonable v0 compute kernel:
- It is simple (no external BLAS), explainable, and the FLOP accounting is explicit and auditable in artifacts.
- Across size and block sweeps, stability is generally good (typical CV ~0.3%–3.8% in these sweeps under a non-fixed governor/EPP).
- It provides meaningful differentiation across 1core/allcore/allthread on this machine.

Default parameter recommendation should favor **repeatability + interpretability**, not absolute peak.

## Final recommendation summary (required block)

Recommended v0 compute kernel:
`bmm` (simple blocked FP64 matmul kernel)

Recommended default problem size:
1536 (M=N=K=1536)

Recommended default block size:
64 (conservative, stable; close to best and less “spiky” than 128 in allthread in this run set)

Recommended timing rule:
Warmup `3` + timed repeats `10` per mode; for each timed repeat, adaptively loop the kernel until elapsed time \( \ge 0.30s \) (`--seconds 0.30`) and record `iters`, `flops_total`, `seconds`, `gflops` per run; use **median GFLOP/s** as the primary point estimate and report IQR/min/max/CV for diagnostics.

Recommended user-facing metric:
Median GFLOP/s for `bmm` at fixed size/block in each reporting mode (1core/allcore/allthread).

Remaining caveats:
- Governor is `powersave` with EPP `balance_performance`; boost/power management likely contributes to run-to-run variance and non-monotonic size effects.
- Hybrid-core scheduling can affect allthread behavior; pinning helps, but “allthread” remains inherently noisier.
- Absolute values are architecture- and policy-dependent; v0 should emphasize stability and interpretability over “peak”.
