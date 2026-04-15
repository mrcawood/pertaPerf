#pragma once

#include <stddef.h>

// Tool identity
#define PORTAPERF_TOOL_NAME "portaPerf_v0"
#define PORTAPERF_TOOL_VERSION "0.0.0-sprint2"
#define PORTAPERF_METHODOLOGY_VERSION "v0-sprint2"

typedef struct {
  // Output control
  const char *json_path;    // if non-NULL, write JSON to this path
  int stdout_json;          // if nonzero, emit JSON to stdout

  int compute_only;
  int memory_only;

  // Overrides (optional; defaults are locked decisions)
  int warmup;
  int repeats;
  double seconds;

  int m, n, k;
  int block;

  size_t memory_bytes;      // 0 => default
} EngineConfig;

typedef struct {
  int exit_code;
} EngineExit;

int engine_run(const EngineConfig *cfg, EngineExit *out_exit);
