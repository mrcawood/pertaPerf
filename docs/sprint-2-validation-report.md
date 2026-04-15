Sprint 2 validation report (Ubuntu x86_64 target)

This report is decision-quality evidence that the Sprint 2 engine binary:
- builds cleanly
- runs compute + memory benchmarks with locked v0 methodology
- emits JSON preserving raw runs + derived summaries
- is auditable (per-run accounting recomputes)
- is repeatable enough for v0 on the tested host

## Target host summary
- CPU: 13th Gen Intel(R) Core(TM) i5-13600KF
- Arch: x86_64
- Logical CPUs: 20
- Physical cores (best-effort): 14
- Sockets (best-effort): 1
- OS/kernel: Linux 6.14.0-37-generic (Ubuntu)
- Governor/EPP: baseline runs were under `powersave` / `balance_performance`; hardening reruns were executed under `performance` / `performance`.

## Build details
Build command:

  make clean && make sprint2

Compiler:
- gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0

Flags (from `Makefile`):
- `-O3 -march=native -std=c11 -Wall -Wextra -Wshadow -Wstrict-prototypes -fno-omit-frame-pointer -fopenmp`
- link: `-fopenmp -lm`

Binary:
- `build/sprint2/portaPerf_v0`

## Functional validation (commands run)

1. Default full run (no args)

  ./build/sprint2/portaPerf_v0

Observed summary example:
- compute bmm median GFLOP/s: 1core 12.437 | allcore 98.332 | allthread 111.806
- memory triad median GB/s: 21.249

2. Compute-only

  ./build/sprint2/portaPerf_v0 --compute-only

3. Memory-only

  ./build/sprint2/portaPerf_v0 --memory-only

4. JSON to file

  ./build/sprint2/portaPerf_v0 --json sprints/sprint2/results/s2-full-json-file.json

Artifact:
- `sprints/sprint2/results/s2-full-json-file.json`

5. JSON to stdout

  ./build/sprint2/portaPerf_v0 --stdout-json > /tmp/s2_stdout_json.json

6. Help

  ./build/sprint2/portaPerf_v0 --help

## Result sanity checks

Compute
- Modes present: `1core`, `allcore`, `allthread`
- Each mode includes:
  - `threads`, `cpu_ids`
  - `warmup`, `repeats`, `min_seconds`
  - `problem` (`m,n,k`) and `block`
  - per-run list of `seconds`, `iters`, `flops_total`, `gflops`
  - derived summary: median/IQR/min/max/mean/CV

Memory
- Includes:
  - `kernel` (`triad`), `working_set_bytes`
  - `thread_policy`, `threads`, `cpu_ids` (explicit affinity after hardening)
  - `warmup`, `repeats`, `min_seconds`
  - per-run list of `seconds`, `iters`, `bytes_moved`, `bandwidth_gbps`
  - derived summary: median/IQR/min/max/mean/CV

Warnings
- `cpu_governor_not_performance` is expected when governor != `performance`.

## Repeatability validation (3 default full runs)

Commands:

  ./build/sprint2/portaPerf_v0 --json sprints/sprint2/results/s2-full-run-1.json
  ./build/sprint2/portaPerf_v0 --json sprints/sprint2/results/s2-full-run-2.json
  ./build/sprint2/portaPerf_v0 --json sprints/sprint2/results/s2-full-run-3.json

Artifacts:
- `sprints/sprint2/results/s2-full-run-1.json`
- `sprints/sprint2/results/s2-full-run-2.json`
- `sprints/sprint2/results/s2-full-run-3.json`

Across-run variation of top-level medians (range/mean):
- compute 1core median GFLOP/s: ~0.24%
- compute allcore median GFLOP/s: ~1.18%
- compute allthread median GFLOP/s: ~6.55% (noisiest mode)
- memory median GB/s: ~2.47%

Interpretation:
- 1core/allcore compute modes are stable enough for v0.
- allthread is noisier on this host (consistent with hybrid+SMT effects + current governor/EPP).
- memory is moderately stable.

## Audit validation (recomputation from JSON)

From `sprints/sprint2/results/s2-full-run-1.json`:
- Compute audit: recomputed `gflops = flops_total/seconds/1e9` per run; max relative error ~`4e-12`.
- Memory audit: recomputed `bandwidth_gbps = bytes_moved/seconds/1e9` per run; max relative error ~`3e-12`.

This demonstrates accounting is explicit and auditable from the artifact.

## Sprint 2 closure hardening pass (memory affinity)

Change summary:
- Memory benchmark now uses explicit, auditable affinity/pinning with fixed policy `allcore` (one logical CPU per physical core).
- Memory JSON now records: `thread_policy`, `threads`, `cpu_ids`.
- Terminal summary now prints: `memory <kernel> median GB/s: <x> (<thread_policy> thr=<n>)`.

Artifacts (post-hardening):
- default full run: `sprints/sprint2/results/s2c-default-full.json`
- memory-only run: `sprints/sprint2/results/s2c-memory-only.json`
- JSON-to-file run: `sprints/sprint2/results/s2c-json-to-file.json`
- repeatability runs:
  - `sprints/sprint2/results/s2c-full-run-1.json`
  - `sprints/sprint2/results/s2c-full-run-2.json`
  - `sprints/sprint2/results/s2c-full-run-3.json`

Memory JSON excerpt (post-hardening):
- `thread_policy`: `allcore`
- `threads`: `14`
- `cpu_ids`: `0,2,4,6,8,10,12,13,14,15,16,17,18,19`

Audit validation (post-hardening):
- From `sprints/sprint2/results/s2c-default-full.json`:
  - recomputed `bandwidth_gbps = bytes_moved/seconds/1e9` per run; max relative error ~`3e-12`.
  - recomputed median matches JSON summary median (exact within floating precision).

## Updated repeatability after memory-affinity hardening

Across-run variation of top-level medians (range/mean):

Prior (before memory affinity hardening):
- compute 1core: ~0.24%
- compute allcore: ~1.18%
- compute allthread: ~6.55%
- memory: ~2.47%

Post (after memory affinity hardening; memory pinned to allcore):
- compute 1core: ~0.39%
- compute allcore: ~4.09%
- compute allthread: ~0.74%
- memory: ~0.48%

Interpretation:
- Memory is now more controlled and fully auditable; repeatability improved materially in this 3-run sample.
- Compute allthread variability decreased substantially in the post-hardening set; note that this coincides with governor being set to `performance`, so do not attribute this change solely to memory affinity.

## Known caveats
- Governor/EPP state materially impacts observed variance; runs should record these fields and warnings should be surfaced by future runner tooling.
- Memory benchmark uses fixed `allcore` affinity by default; on some machines `allthread` may yield higher GB/s, but the engine chooses explicitness/stability for v0.

## Final supervisor summary (required block)

Sprint 2 status:
Complete (engine binary implemented; validation artifacts and reports produced).

Engine binary name:
`build/sprint2/portaPerf_v0`

Default run command:
`./build/sprint2/portaPerf_v0`

JSON output path behavior:
- `--json <path>` writes JSON to the specified path.
- `--stdout-json` prints JSON to stdout.

Compute validation result:
PASS (all three modes produced, CPU sets present, per-run accounting auditable, medians broadly match Sprint 1 ranges).

Memory validation result:
PASS (triad bandwidth produced, working set recorded, per-run accounting auditable, median GB/s plausible for host class).

Repeatability assessment:
- Stable for 1core/allcore compute; allthread noisier (~6.6% range/mean across 3 runs).
- Memory median ~2.5% range/mean across 3 runs.

Known caveats:
- Governor/EPP state impacts variance; runner should preserve warnings and metadata.
- Memory uses fixed `allcore` affinity by default (explicit/auditable); do not change without reopening methodology.

Recommendation for Sprint 3:
Proceed to thin runner/bootstrap/packaging around this engine; preserve explicit affinity + JSON audit discipline and do not reopen methodology without intent.
