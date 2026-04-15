#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
  const char *kernel;   // "fma" | "bmm"
  const char *mode;     // "1core" | "allcore" | "allthread"
  int warmup;
  int repeats;
  double min_seconds;   // per timed run, adaptive inner loops

  // FMA kernel params
  size_t vec_len;       // number of doubles

  // Blocked matmul params
  int m, n, k;
  int block;
} BenchConfig;

typedef struct {
  int logical_cpus;
  int physical_cores;
} CpuInfo;

// Timing
double now_seconds_monotonic_raw(void);

// CPU topology / affinity
CpuInfo cpu_info_detect(void);
int set_affinity_1core(void);
int set_affinity_allthread(void);
int set_affinity_allcore(int *out_threads);
int get_cpu_list_1core(int *out_cpus, int cap);
int get_cpu_list_allthread(int *out_cpus, int cap);
int get_cpu_list_allcore(int *out_cpus, int cap);

// Output
int write_csv_header_if_needed(const char *path);
int append_csv_row(const char *path,
                   const char *kernel,
                   const char *mode,
                   int threads,
                   size_t vec_len,
                   int m, int n, int k, int block,
                   int iters,
                   double flops_total,
                   const char *cpu_ids,
                   int run_idx,
                   double seconds,
                   double gflops);

// Kernels
double kernel_fma_run(const BenchConfig *cfg, int threads, double min_seconds, double *out_gflops, int *out_iters, double *out_flops_total);
double kernel_bmm_run(const BenchConfig *cfg, int threads, double min_seconds, double *out_gflops, int *out_iters, double *out_flops_total);
