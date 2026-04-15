#include "bench.h"

#include <math.h>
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

// Prevent full optimization away.
static volatile double g_sink = 0.0;

double kernel_fma_run(const BenchConfig *cfg,
                      int threads,
                      double min_seconds,
                      double *out_gflops,
                      int *out_iters,
                      double *out_flops_total) {
  const size_t n = cfg->vec_len > 0 ? cfg->vec_len : (size_t)(64 * 1024 * 1024 / sizeof(double));
  double *a = (double *)xcalloc(n, sizeof(double));
  double *b = (double *)xcalloc(n, sizeof(double));
  double *c = (double *)xcalloc(n, sizeof(double));

  for (size_t i = 0; i < n; i++) {
    a[i] = 1.0 + (double)(i & 7) * 1e-3;
    b[i] = 1.5 + (double)(i & 3) * 1e-3;
    c[i] = 0.25;
  }

  omp_set_dynamic(0);
  omp_set_num_threads(threads);

  // Each iteration does 2 flops per element (mul+add) assuming FMA-equivalent.
  const double flops_per_iter = 2.0 * (double)n;

  int iters = 1;
  double seconds = 0.0;
  double sum = 0.0;
  while (1) {
    double t0 = now_seconds_monotonic_raw();
    for (int it = 0; it < iters; it++) {
      double local = 0.0;
      #pragma omp parallel for reduction(+:local) schedule(static)
      for (size_t i = 0; i < n; i++) {
        // Encourage vectorization; keep a use to avoid dead stores.
        c[i] = a[i] * b[i] + c[i];
        local += c[i];
      }
      sum += local * 1e-30; // keep bounded
    }
    double t1 = now_seconds_monotonic_raw();
    seconds = t1 - t0;
    if (seconds >= min_seconds) break;
    if (iters > (1 << 28)) break;
    iters *= 2;
  }

  g_sink += sum;
  free(a); free(b); free(c);

  const double total_flops = flops_per_iter * (double)iters;
  const double gflops = (seconds > 0.0) ? (total_flops / seconds / 1e9) : 0.0;
  if (out_gflops) *out_gflops = gflops;
  if (out_iters) *out_iters = iters;
  if (out_flops_total) *out_flops_total = total_flops;
  return seconds;
}

static inline size_t idx(int row, int col, int ld) {
  return (size_t)row * (size_t)ld + (size_t)col;
}

double kernel_bmm_run(const BenchConfig *cfg,
                      int threads,
                      double min_seconds,
                      double *out_gflops,
                      int *out_iters,
                      double *out_flops_total) {
  const int M = cfg->m > 0 ? cfg->m : 1024;
  const int N = cfg->n > 0 ? cfg->n : 1024;
  const int K = cfg->k > 0 ? cfg->k : 1024;
  const int B = cfg->block > 0 ? cfg->block : 64;

  double *A = (double *)xcalloc((size_t)M * (size_t)K, sizeof(double));
  double *Bmat = (double *)xcalloc((size_t)K * (size_t)N, sizeof(double));
  double *C = (double *)xcalloc((size_t)M * (size_t)N, sizeof(double));

  for (int i = 0; i < M * K; i++) A[i] = 0.001 + (double)(i & 7) * 1e-3;
  for (int i = 0; i < K * N; i++) Bmat[i] = 0.002 + (double)(i & 3) * 1e-3;
  for (int i = 0; i < M * N; i++) C[i] = 0.0;

  omp_set_dynamic(0);
  omp_set_num_threads(threads);

  // Approx flops per GEMM = 2*M*N*K
  const double flops_per_iter = 2.0 * (double)M * (double)N * (double)K;

  int iters = 1;
  double seconds = 0.0;
  double checksum = 0.0;
  while (1) {
    // Reset C each outer timing to keep comparable work.
    memset(C, 0, (size_t)M * (size_t)N * sizeof(double));

    double t0 = now_seconds_monotonic_raw();
    for (int it = 0; it < iters; it++) {
      #pragma omp parallel for collapse(2) schedule(static)
      for (int ii = 0; ii < M; ii += B) {
        for (int jj = 0; jj < N; jj += B) {
          int i_max = ii + B; if (i_max > M) i_max = M;
          int j_max = jj + B; if (j_max > N) j_max = N;
          for (int kk = 0; kk < K; kk += B) {
            int k_max = kk + B; if (k_max > K) k_max = K;
            for (int i = ii; i < i_max; i++) {
              for (int k = kk; k < k_max; k++) {
                const double a = A[idx(i, k, K)];
                const size_t b_row = (size_t)k * (size_t)N;
                for (int j = jj; j < j_max; j++) {
                  C[idx(i, j, N)] += a * Bmat[b_row + (size_t)j];
                }
              }
            }
          }
        }
      }
    }
    double t1 = now_seconds_monotonic_raw();
    seconds = t1 - t0;
    if (seconds >= min_seconds) break;
    if (iters > (1 << 20)) break;
    iters *= 2;
  }

  // Light checksum to keep the compiler honest.
  for (int i = 0; i < M * N; i += (M * N / 1024 + 1)) checksum += C[i];
  g_sink += checksum * 1e-30;

  free(A); free(Bmat); free(C);

  const double total_flops = flops_per_iter * (double)iters;
  const double gflops = (seconds > 0.0) ? (total_flops / seconds / 1e9) : 0.0;
  if (out_gflops) *out_gflops = gflops;
  if (out_iters) *out_iters = iters;
  if (out_flops_total) *out_flops_total = total_flops;
  return seconds;
}

