#include "compute_bmm.h"

#include "cpu_affinity.h"
#include "stats.h"
#include "timeutil.h"

#include <errno.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *xcalloc(size_t n, size_t sz) {
  void *p = calloc(n, sz);
  if (!p) {
    fprintf(stderr, "out of memory\n");
    abort();
  }
  return p;
}

static inline size_t idx(int row, int col, int ld) {
  return (size_t)row * (size_t)ld + (size_t)col;
}

static void bmm_gemm_blocked(const double *A, const double *B, double *C,
                             int M, int N, int K, int Bsz) {
  #pragma omp parallel for collapse(2) schedule(static)
  for (int ii = 0; ii < M; ii += Bsz) {
    for (int jj = 0; jj < N; jj += Bsz) {
      int i_max = ii + Bsz; if (i_max > M) i_max = M;
      int j_max = jj + Bsz; if (j_max > N) j_max = N;
      for (int kk = 0; kk < K; kk += Bsz) {
        int k_max = kk + Bsz; if (k_max > K) k_max = K;
        for (int i = ii; i < i_max; i++) {
          for (int k = kk; k < k_max; k++) {
            const double a = A[idx(i, k, K)];
            const size_t b_row = (size_t)k * (size_t)N;
            for (int j = jj; j < j_max; j++) {
              C[idx(i, j, N)] += a * B[b_row + (size_t)j];
            }
          }
        }
      }
    }
  }
}

static double run_one_timed_repeat(const double *A, const double *B, double *C,
                                  int M, int N, int K, int block,
                                  double min_seconds,
                                  int *out_iters,
                                  double *out_flops_total) {
  const double flops_per_iter = 2.0 * (double)M * (double)N * (double)K;
  int iters = 1;
  double seconds = 0.0;

  while (1) {
    memset(C, 0, (size_t)M * (size_t)N * sizeof(double));
    double t0 = now_seconds_monotonic_raw();
    for (int it = 0; it < iters; it++) {
      bmm_gemm_blocked(A, B, C, M, N, K, block);
    }
    double t1 = now_seconds_monotonic_raw();
    seconds = t1 - t0;
    if (seconds >= min_seconds) break;
    if (iters > (1 << 20)) break;
    iters *= 2;
  }

  if (out_iters) *out_iters = iters;
  if (out_flops_total) *out_flops_total = flops_per_iter * (double)iters;
  return seconds;
}

static int fill_mode(ComputeModeResult *mr,
                     const char *mode,
                     const EngineConfig *cfg,
                     int threads,
                     const int *cpus,
                     int cpu_count,
                     int *io_affinity_failed) {
  memset(mr, 0, sizeof(*mr));
  mr->mode = mode;
  mr->threads = threads;
  mr->warmup = cfg->warmup;
  mr->repeats = cfg->repeats;
  mr->min_seconds = cfg->seconds;
  mr->m = cfg->m; mr->n = cfg->n; mr->k = cfg->k;
  mr->block = cfg->block;
  cpu_ids_to_string(cpus, cpu_count, mr->cpu_ids, sizeof(mr->cpu_ids));

  if (set_affinity_from_list(cpus, cpu_count) != 0) {
    *io_affinity_failed = 1;
  }

  omp_set_dynamic(0);
  omp_set_num_threads(threads);

  const int M = cfg->m, N = cfg->n, K = cfg->k, Bsz = cfg->block;
  double *A = (double *)xcalloc((size_t)M * (size_t)K, sizeof(double));
  double *B = (double *)xcalloc((size_t)K * (size_t)N, sizeof(double));
  double *C = (double *)xcalloc((size_t)M * (size_t)N, sizeof(double));

  for (int i = 0; i < M * K; i++) A[i] = 0.001 + (double)(i & 7) * 1e-3;
  for (int i = 0; i < K * N; i++) B[i] = 0.002 + (double)(i & 3) * 1e-3;

  // Warmup (not recorded)
  for (int w = 0; w < cfg->warmup; w++) {
    int iters = 0;
    double flops_total = 0.0;
    (void)run_one_timed_repeat(A, B, C, M, N, K, Bsz, cfg->seconds, &iters, &flops_total);
  }

  mr->runs = (ComputeRun *)calloc((size_t)cfg->repeats, sizeof(ComputeRun));
  if (!mr->runs) return -1;

  for (int r = 0; r < cfg->repeats; r++) {
    int iters = 0;
    double flops_total = 0.0;
    double sec = run_one_timed_repeat(A, B, C, M, N, K, Bsz, cfg->seconds, &iters, &flops_total);
    double gflops = (sec > 0.0) ? (flops_total / sec / 1e9) : 0.0;
    mr->runs[r] = (ComputeRun){
      .seconds = sec,
      .iters = iters,
      .flops_total = flops_total,
      .gflops = gflops,
    };
  }

  double *xs = (double *)calloc((size_t)cfg->repeats, sizeof(double));
  if (!xs) return -1;
  for (int i = 0; i < cfg->repeats; i++) xs[i] = mr->runs[i].gflops;
  Stats st;
  if (stats_compute(xs, cfg->repeats, &st) != 0) { free(xs); return -1; }
  free(xs);

  mr->median_gflops = st.median;
  mr->iqr_gflops = st.q3 - st.q1;
  mr->min_gflops = st.min;
  mr->max_gflops = st.max;
  mr->mean_gflops = st.mean;
  mr->cv_gflops = st.cv;

  // small checksum to avoid full dead-code removal
  double chk = 0.0;
  for (int i = 0; i < M * N; i += (M * N / 1024 + 1)) chk += C[i];
  static volatile double sink = 0.0;
  sink += chk * 1e-30;

  free(A); free(B); free(C);
  return 0;
}

void compute_result_free(ComputeResult *r) {
  if (!r) return;
  free(r->mode_1core.runs);
  free(r->mode_allcore.runs);
  free(r->mode_allthread.runs);
  memset(r, 0, sizeof(*r));
}

int compute_run_bmm(const EngineConfig *cfg, ComputeResult *out, int *out_affinity_failed) {
  if (!cfg || !out || !out_affinity_failed) return -1;
  memset(out, 0, sizeof(*out));
  *out_affinity_failed = 0;

  CpuInfo info = cpu_info_detect();
  int cpus[256];

  // 1core
  int c1 = cpu_list_1core(cpus, (int)(sizeof(cpus)/sizeof(cpus[0])));
  if (fill_mode(&out->mode_1core, "1core", cfg, 1, cpus, c1, out_affinity_failed) != 0) return -1;

  // allcore: threads = physical_cores if determinable, otherwise 1
  int c2 = cpu_list_allcore(cpus, (int)(sizeof(cpus)/sizeof(cpus[0])));
  int thr_allcore = (c2 > 0) ? c2 : (info.physical_cores > 0 ? info.physical_cores : 1);
  if (c2 <= 0) { cpus[0] = 0; c2 = 1; }
  if (fill_mode(&out->mode_allcore, "allcore", cfg, thr_allcore, cpus, c2, out_affinity_failed) != 0) return -1;

  // allthread
  int c3 = cpu_list_allthread(cpus, (int)(sizeof(cpus)/sizeof(cpus[0])));
  int thr_allthread = (c3 > 0) ? c3 : info.logical_cpus;
  if (c3 <= 0) { cpus[0] = 0; c3 = 1; thr_allthread = 1; }
  if (fill_mode(&out->mode_allthread, "allthread", cfg, thr_allthread, cpus, c3, out_affinity_failed) != 0) return -1;

  return 0;
}

