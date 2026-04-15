Sprint 3 validation report (runner/bootstrap PoC)

Target host summary
- OS: Linux (Ubuntu)
- Arch: x86_64
- Runner entrypoint: `./run.sh`
- Engine binary: `build/sprint2/portaPerf_v0`

## Validation passes

### A. Fresh-path validation
Simulated by deleting the engine binary and running the runner from repo root:

  rm -f build/sprint2/portaPerf_v0
  ./run.sh

Observed behavior:
- runner performed environment checks
- runner built the engine via `make sprint2`
- runner invoked the engine with default behavior
- JSON artifact written under `results/` and `results/latest.json` updated

Artifacts:
- JSON: `results/20260415-114438Z.json`
- Log: `sprints/sprint3/results/fresh-path.log`

### B. Reuse-path validation
Ran the runner again with the engine already present:

  ./run.sh

Observed behavior:
- runner reused existing engine (no rebuild)
- JSON artifact written under `results/` and `results/latest.json` updated

Artifacts:
- JSON: `results/20260415-124834Z.json`
- Log: `sprints/sprint3/results/reuse-path.log`

### C. Help/CLI validation

1. Runner help:

  ./run.sh --help

Artifact:
- Log: `sprints/sprint3/results/runner-help.log`

2. Compute-only + explicit JSON output:

  ./run.sh --compute-only --json sprints/sprint3/results/runner-compute-only.json

Artifacts:
- JSON: `sprints/sprint3/results/runner-compute-only.json`
- Log: `sprints/sprint3/results/runner-compute-only.log`

3. Memory-only + explicit JSON output:

  ./run.sh --memory-only --json sprints/sprint3/results/runner-memory-only.json

Artifacts:
- JSON: `sprints/sprint3/results/runner-memory-only.json`
- Log: `sprints/sprint3/results/runner-memory-only.log`

### D. Failure-path validation
Unknown runner argument:

  ./run.sh --nope

Observed behavior:
- runner failed clearly with nonzero exit code and a useful error message

Artifacts:
- stderr: `sprints/sprint3/results/failure-unknown-flag.err`

### E. Output validation
- Engine summary still appears in runner output (runner does not suppress it).
- Engine warnings still appear (runner does not filter output).
- JSON artifacts are written to the documented locations.

### F. Boundary validation
- Runner remains thin:
  - it does not implement benchmark logic
  - it only builds/reuses the engine and invokes it with `--json <path>`
  - all metrics, warnings, and JSON content come from the engine

## Explicit confirmation: engine methodology/schema not reopened
- `run.sh` does not pass any non-default methodology overrides unless explicitly provided by the user.
- Runner does not post-process engine JSON and does not define a new result format.

## Final supervisor summary (required block)

Sprint 3 status:
Complete (runner implemented, validated, and documented).

Runner entrypoint:
`./run.sh`

Default user flow:
`git clone` -> `cd repo` -> `./run.sh` -> read summary -> find JSON in `results/` (and `results/latest.json`).

Build/reuse behavior:
- builds engine via `make sprint2` if missing
- otherwise reuses `build/sprint2/portaPerf_v0`

Default JSON artifact behavior:
- writes `results/<timestamp>.json`
- updates `results/latest.json` symlink
- `--json <path>` overrides destination and does not touch `results/latest.json`

CLI validation result:
PASS (`--help`, `--compute-only`, `--memory-only`, `--json <path>` validated).

Failure-path validation result:
PASS (unknown flag fails clearly; stderr artifact preserved).

Engine boundary preserved:
Yes (runner does not duplicate benchmark logic or rewrite warnings/output).

Known caveats:
- PoC runner intentionally supports Linux x86_64 only.
- Runner does not set governor; relies on engine metadata/warnings.

Recommendation for next step:
Proceed to packaging polish as needed, but keep runner thin and preserve engine methodology/schema discipline.
