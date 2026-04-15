Sprint 3: thin runner/bootstrap layer

What Sprint 3 adds
- A single repo-local entrypoint: `./run.sh`
- A predictable default results location under `results/`
- Lightweight environment checks and build/reuse behavior for the Sprint 2 engine

Default user flow (PoC)
  git clone <repo>
  cd <repo>
  ./run.sh

Build behavior
- If `build/sprint2/portaPerf_v0` exists and is executable, `run.sh` reuses it.
- Otherwise, `run.sh` builds it using:
  - `make sprint2`

Output behavior
- Default: writes JSON to `results/<timestamp>.json` and updates `results/latest.json` symlink.
- If `--json <path>` is provided, writes JSON to that path and does not touch `results/latest.json`.

Runner CLI behavior
- `./run.sh` runs a default engine run and writes JSON to `results/`.
- `./run.sh --help` shows runner help.
- `./run.sh --compute-only` forwards to engine.
- `./run.sh --memory-only` forwards to engine.
- `./run.sh --json <path>` forwards to engine and uses that path.

Validation artifacts
- Runner validation logs and JSON artifacts live in `sprints/sprint3/results/`.
