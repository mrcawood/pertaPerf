#pragma once

#include "engine.h"

typedef struct {
  double seconds;
  int iters;
  double bytes_moved;
  double bandwidth_gbps;
} MemoryRun;

typedef struct {
  const char *kernel;        // "triad"
  const char *thread_policy; // "allcore" (fixed default)
  int threads;
  char cpu_ids[1024];
  size_t working_set_bytes;  // effective allocation for arrays
  int warmup;
  int repeats;
  double min_seconds;

  MemoryRun *runs;           // length repeats

  double median_bandwidth_gbps;
  double iqr_bandwidth_gbps;
  double min_bandwidth_gbps;
  double max_bandwidth_gbps;
  double mean_bandwidth_gbps;
  double cv_bandwidth_gbps;
} MemoryResult;

void memory_result_free(MemoryResult *r);

// Runs STREAM-like triad with adaptive iters. Returns 0 on success.
// Sets out_alloc_clamped if working set was reduced from requested/default.
int memory_run_stream(const EngineConfig *cfg,
                      unsigned long long mem_total_bytes,
                      MemoryResult *out,
                      int *out_alloc_clamped,
                      int *out_affinity_failed);

