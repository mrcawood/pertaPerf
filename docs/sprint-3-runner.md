Sprint 3 runner: design + behavior

Goal
- Provide a thin repo-local PoC runner around the stable Sprint 2 engine.
- The runner must build/reuse the engine and manage output paths.
- The engine remains the source of truth for:
  - benchmark execution
  - methodology defaults
  - warnings/caveats
  - JSON schema and raw evidence

Entrypoint
- `./run.sh`

Supported environment (v0 PoC)
- Linux
- x86_64
- repo-local build via `make sprint2`

Runner responsibilities (and boundaries)
- Checks:
  - OS and arch (best-effort)
  - required build tools if a build is needed (`make`, `gcc`)
  - writable output directory
- Build/reuse:
  - reuse `build/sprint2/portaPerf_v0` if present and executable
  - otherwise build via `make sprint2`
- Output management:
  - default JSON output: `results/<timestamp>.json`
  - update `results/latest.json` symlink to the most recent run
  - allow `--json <path>` override (no `latest.json` updates in this case)
- CLI forwarding:
  - forwards known safe engine flags
  - rejects unknown runner flags clearly

Default JSON artifact convention
- timestamped file: `results/YYYYMMDD-HHMMSSZ.json`
- symlink alias: `results/latest.json`

Known limitations
- The runner is intentionally narrow: Linux x86_64 only for the current PoC.
- It does not attempt deep distro detection.
- It does not modify governor or system settings; it relies on engine warnings.
