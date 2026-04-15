#!/usr/bin/env bash
set -euo pipefail

ENGINE_BIN="build/sprint2/portaPerf_v0"
RESULTS_DIR="results"

ts_utc() {
  date -u +"%Y%m%d-%H%M%SZ"
}

die() {
  echo "run.sh: error: $*" >&2
  exit 2
}

usage() {
  cat <<'EOF'
portaPerf PoC runner

Usage:
  ./run.sh [engine options]

Examples:
  ./run.sh
  ./run.sh --compute-only
  ./run.sh --memory-only
  ./run.sh --json /tmp/out.json

Runner behavior:
- Performs lightweight environment checks (Linux x86_64 for this PoC).
- Reuses existing engine binary if present; otherwise builds it via `make sprint2`.
- Writes a JSON artifact to `results/<timestamp>.json` by default and updates `results/latest.json`.
- Prints brief wrapper status messages without suppressing engine output/warnings.

Notes:
- Runner forwards most arguments to the engine after light validation.
- Use `./build/sprint2/portaPerf_v0 --help` for full engine CLI.
EOF
}

require_cmd() {
  command -v "$1" >/dev/null 2>&1 || die "missing required command: $1"
}

check_env() {
  local os arch
  os="$(uname -s)"
  arch="$(uname -m)"
  if [[ "$os" != "Linux" ]]; then
    die "unsupported OS for v0 PoC: $os (expected Linux)"
  fi
  if [[ "$arch" != "x86_64" ]]; then
    die "unsupported arch for v0 PoC: $arch (expected x86_64)"
  fi
}

ensure_engine() {
  if [[ -x "$ENGINE_BIN" ]]; then
    echo "run.sh: using existing engine: $ENGINE_BIN"
    return 0
  fi

echo "run.sh: engine not found, building..."
  require_cmd make
  require_cmd gcc
  make sprint2 || die "engine build failed"
  [[ -x "$ENGINE_BIN" ]] || die "engine build did not produce $ENGINE_BIN"
  echo "run.sh: engine built: $ENGINE_BIN"
}

is_supported_flag() {
  case "$1" in
    --help|-h|--compute-only|--memory-only|--stdout-json) return 0 ;;
    --json|--warmup|--repeats|--seconds|--m|--n|--k|--block|--memory-bytes) return 0 ;;
    *) return 1 ;;
  esac
}

main() {
  if [[ "${1:-}" == "--help" || "${1:-}" == "-h" ]]; then
    usage
    exit 0
  fi

check_env

echo "run.sh: checking environment... ok"
ensure_engine

mkdir -p "$RESULTS_DIR" || die "cannot create results directory: $RESULTS_DIR"
touch "$RESULTS_DIR/.writable" 2>/dev/null || die "results directory not writable: $RESULTS_DIR"
rm -f "$RESULTS_DIR/.writable" >/dev/null 2>&1 || true

local default_json
default_json="$RESULTS_DIR/$(ts_utc).json"

local user_json=""
local passthrough=()

while [[ $# -gt 0 ]]; do
  local a="$1"
  if ! is_supported_flag "$a"; then
    die "unknown/unsupported runner flag: $a"
  fi
  case "$a" in
    --json)
      [[ $# -ge 2 ]] || die "--json requires a path"
      user_json="$2"
      passthrough+=("--json" "$2")
      shift 2
      ;;
    --warmup|--repeats|--seconds|--m|--n|--k|--block|--memory-bytes)
      [[ $# -ge 2 ]] || die "$a requires a value"
      passthrough+=("$a" "$2")
      shift 2
      ;;
    *)
      passthrough+=("$a")
      shift
      ;;
  esac
done

echo "run.sh: running benchmark..."

if [[ -n "$user_json" ]]; then
  "$ENGINE_BIN" "${passthrough[@]}"
  echo "run.sh: json written to: $user_json"
else
  "$ENGINE_BIN" --json "$default_json" "${passthrough[@]}"
  ln -sf "$(basename "$default_json")" "$RESULTS_DIR/latest.json"
  echo "run.sh: json written to: $default_json"
  echo "run.sh: latest alias: $RESULTS_DIR/latest.json"
fi

echo "run.sh: done"
}

main "$@"

