#include "bench.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static int file_exists(const char *path) {
  FILE *f = fopen(path, "r");
  if (!f) return 0;
  fclose(f);
  return 1;
}

int write_csv_header_if_needed(const char *path) {
  if (file_exists(path)) return 0;
  FILE *f = fopen(path, "w");
  if (!f) return -1;
  fprintf(f,
          "kernel,mode,threads,vec_len,m,n,k,block,iters,flops_total,cpu_ids,run_idx,seconds,gflops\n");
  fclose(f);
  return 0;
}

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
                   double gflops) {
  FILE *f = fopen(path, "a");
  if (!f) return -1;
  // Keep output stable and easy to parse (no locale formatting).
  // cpu_ids contains commas; wrap it in quotes for CSV compatibility.
  fprintf(f, "%s,%s,%d,%zu,%d,%d,%d,%d,%d,%.0f,\"%s\",%d,%.9f,%.3f\n",
          kernel, mode, threads, vec_len, m, n, k, block,
          iters, flops_total, cpu_ids ? cpu_ids : "",
          run_idx, seconds, gflops);
  fclose(f);
  return 0;
}

