#pragma once

#include "engine.h"

typedef struct {
  double seconds;
  int iters;
  double flops_total;
  double gflops;
} ComputeRun;

typedef struct {
  const char *mode;     // "1core" | "allcore" | "allthread"
  int threads;
  char cpu_ids[1024];

  int warmup;
  int repeats;
  double min_seconds;

  int m, n, k;
  int block;

  ComputeRun *runs;     // length repeats

  // summary over runs[].gflops
  double median_gflops;
  double iqr_gflops;
  double min_gflops;
  double max_gflops;
  double mean_gflops;
  double cv_gflops;
} ComputeModeResult;

typedef struct {
  ComputeModeResult mode_1core;
  ComputeModeResult mode_allcore;
  ComputeModeResult mode_allthread;
} ComputeResult;

void compute_result_free(ComputeResult *r);

// Returns 0 on success, nonzero on failure. Fills warnings on affinity failures, etc. at engine layer.
int compute_run_bmm(const EngineConfig *cfg, ComputeResult *out, int *out_affinity_failed);

