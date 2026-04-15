Sprint 2: v0 benchmark engine

Build
  make sprint2

Run (default full run)
  ./build/sprint2/portaPerf_v0

Run (write JSON to file)
  ./build/sprint2/portaPerf_v0 --json sprints/sprint2/results/run.json

Run (emit JSON to stdout)
  ./build/sprint2/portaPerf_v0 --stdout-json > run.json

Help
  ./build/sprint2/portaPerf_v0 --help

Output
- By default prints a concise summary to stdout.
- Optional JSON:
  - `--json <path>` writes a JSON result file
  - `--stdout-json` emits JSON to stdout

CLI options
- `--compute-only`: run compute benchmark only
- `--memory-only`: run memory benchmark only
- `--warmup N`: override warmup (default 3)
- `--repeats N`: override repeats (default 10)
- `--seconds S`: override per-repeat minimum timed duration (default 0.30)
- `--m M --n N --k K`: override compute size (default 1536)
- `--block B`: override compute block size (default 64)
- `--memory-bytes BYTES`: override memory working set size (default chosen by tool)

What the engine does (v0)
- Collects lightweight host metadata.
- Compute: runs blocked FP64 matmul (`bmm`) in `1core` / `allcore` / `allthread` modes, with explicit CPU affinity and auditable per-run FLOP accounting.
- Memory: runs a STREAM-like triad sustained bandwidth benchmark and reports GB/s with auditable bytes-moved accounting.
  - Memory thread placement is explicit and auditable:
    - fixed policy: `allcore` (one logical CPU per physical core)
    - JSON includes `thread_policy`, `threads`, and `cpu_ids`

Where results are written
- If you pass `--json <path>`, the JSON file is written exactly to that path.
- Sprint 2 examples/validation artifacts live under `sprints/sprint2/results/`.
