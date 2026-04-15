Sprint 2 engine design

Scope
- Single local CLI binary for v0.
- Compute: locked Sprint 1 `bmm` methodology across 1core/allcore/allthread.
- Memory: simple STREAM-like triad sustained bandwidth (GB/s).
- Output: concise terminal summary + structured JSON (includes raw per-run evidence).

Non-goals (explicit)
- No hosted bootstrap / `curl | sh`
- No upload/networking
- No external math libraries (no BLAS)
- No GPU, NUMA tuning, or cross-platform packaging in this sprint

Repo layout
- Engine source: `sprints/sprint2/src/`
- Results/artifacts (examples, validation): `sprints/sprint2/results/`
- Build output: `build/sprint2/portaPerf_v0`

Build
- `make sprint2`

CLI behavior (v0)
- No args: runs compute + memory with defaults, prints concise summary.
- `--json <path>`: writes JSON result to a file.
- `--stdout-json`: emits JSON to stdout.
- `--compute-only` / `--memory-only`: run one section only.
- Optional overrides: `--warmup`, `--repeats`, `--seconds`, `--m/--n/--k`, `--block`, `--memory-bytes`.

Engine architecture (high-level)
- `main.c`: argument parsing + basic validation, then calls `engine_run`.
- `engine.c`: orchestrates:
  - metadata collection (`host_info_collect`)
  - compute execution (`compute_run_bmm`) unless disabled
  - memory execution (`memory_run_stream`) unless disabled
  - warning collection
  - JSON assembly (single in-memory buffer) + optional file/stdout output
  - concise terminal summary
- `json_writer.c`: minimal JSON builder (no external dependencies).
- `stats.c`: mean/median/percentiles/CV for derived summaries.

Compute path (bmm)
- Kernel: blocked FP64 matmul (GEMM-like), OpenMP parallel over block tiles.
- Modes:
  - `1core`: 1 thread, pinned to CPU 0
  - `allcore`: threads = physical core count, pinned to 1 logical CPU per physical core (unique `(package_id, core_id)` via sysfs)
  - `allthread`: threads = online logical CPUs, pinned to all online logical CPUs
- Timing rule:
  - warmup `3`
  - repeats `10`
  - each timed repeat adaptively doubles `iters` until elapsed seconds >= `0.30`
- Auditable accounting:
  - `flops_per_iter = 2*m*n*k`
  - `flops_total = flops_per_iter * iters`
  - `gflops = flops_total / seconds / 1e9`
  - JSON preserves per-run `seconds/iters/flops_total/gflops` plus derived summary stats.

Memory path (STREAM-like triad)
- Kernel: triad `a[i] = b[i] + scalar*c[i]` over `double` arrays.
- Thread placement (fixed, explicit, auditable):
  - default policy: `allcore` (one logical CPU per physical core)
  - engine sets `sched_setaffinity()` to the selected CPU list and sets OpenMP thread count to the number of selected CPUs
  - JSON records `thread_policy`, `threads`, `cpu_ids`
- Working set:
  - default `8x` LLC if detectable, else `512 MiB`
  - clamped to `[64 MiB, min(total_mem/4, 2 GiB)]`
  - working set is split across three arrays; JSON reports `working_set_bytes`.
- Timing rule:
  - warmup `3`
  - repeats `10`
  - each timed repeat adaptively doubles `iters` until elapsed seconds >= `0.30`
- Auditable accounting:
  - bytes moved per element per pass: 24 bytes (read b + read c + write a, all doubles)
  - `bytes_moved = iters * n * 24`
  - `bandwidth_gbps = bytes_moved / seconds / 1e9`

Host metadata (lightweight)
At minimum:
- timestamp (UTC), hostname
- OS/kernel string, arch
- CPU model name
- logical CPU count, physical core count (best-effort), socket count (best-effort)
- page size, total system memory
- governor/EPP when readable (sysfs)

Warnings / caveats (non-fatal)
- `cpu_governor_not_performance` if governor != `performance`
- `physical_core_count_unknown` if physical core count can't be determined
- `affinity_setting_failed` if pinning fails
- `memory_affinity_setting_failed` if memory pinning fails
- `memory_working_set_clamped` if requested/default memory working set was clamped

JSON schema (stable sections)
Top-level keys:
- `tool`: name, version
- `methodology`: methodology version + defaults used
- `host`: identification-only metadata
- `compute`: per-mode raw runs + summary stats (or null/failed object)
- `memory`: raw runs + summary stats (or null/failed object)
- `warnings`: list of warning strings
- `exit_status`: success/partial flags

Known limitations (current)
- Memory uses fixed `allcore` affinity by default; performance may differ from `allthread` on some machines (deliberate choice for stability/auditability).
- No git commit embedding yet (repo is not currently a git repo).
