Sprint 3 handoff: what you can assume

Engine binary name
- `build/sprint2/portaPerf_v0`

Default invocation
- `./build/sprint2/portaPerf_v0`

JSON output behavior
- `--json <path>` writes JSON to the specified path.
- `--stdout-json` emits JSON to stdout.

Stable engine behaviors (do not change in Sprint 3)
- Compute methodology is locked from Sprint 1:
  - kernel: `bmm`
  - default size: `M=N=K=1536`
  - block: `64`
  - modes: `1core`, `allcore`, `allthread`
  - warmup `3`, repeats `10`, each repeat loops until elapsed >= `0.30s`
  - per-run accounting: `flops_total`, `iters`, `seconds`, `gflops` preserved in JSON
  - point estimate: median GFLOP/s, with IQR/min/max/mean/CV retained
- Memory methodology is now explicit and auditable:
  - kernel: STREAM-like `triad`
  - working set: default `8x` LLC if detectable else `512 MiB`, clamped to safe bounds
  - warmup/repeats/min-seconds: same pattern as compute (3/10/0.30s)
  - thread placement: fixed policy `allcore` with explicit `sched_setaffinity()`
  - memory JSON includes `thread_policy`, `threads`, `cpu_ids`, per-run bytes/seconds/bandwidth

What Sprint 3 should focus on
- Thin runner/bootstrap/packaging around the existing engine:
  - a simple `run.sh` wrapper or installer path
  - CLI UX polish without altering methodology defaults
  - preserve JSON schema and raw evidence discipline

Warnings/caveats Sprint 3 should surface (do not hide)
- `cpu_governor_not_performance` (if governor != performance)
- `affinity_setting_failed` / `memory_affinity_setting_failed`
- `memory_working_set_clamped`
- Hybrid CPU + SMT can make `allthread` compute noisier on some hosts.

What Sprint 3 should not change unless explicitly reopening methodology
- compute kernel or defaults (size/block)
- compute mode definitions and CPU-set selection logic
- memory thread placement policy (`allcore`) or bytes-moved accounting
- removal of raw per-run lists from JSON
