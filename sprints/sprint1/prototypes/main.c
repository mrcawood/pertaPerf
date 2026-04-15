#define _GNU_SOURCE

#include "bench.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void usage(const char *argv0) {
  fprintf(stderr,
          "usage: %s --kernel {fma|bmm} --mode {1core|allcore|allthread} [options]\n"
          "\n"
          "options:\n"
          "  --warmup N           warmup runs (default 5)\n"
          "  --repeats N          timed runs (default 20)\n"
          "  --seconds S          minimum seconds per timed run (default 0.20)\n"
          "\n"
          "  --vec-len N          fma: vector length in doubles (default ~64MiB)\n"
          "  --m M --n N --k K    bmm: matrix dims (default 1024)\n"
          "  --block B            bmm: block size (default 64)\n",
          argv0);
}

static int streq(const char *a, const char *b) { return strcmp(a, b) == 0; }

static void default_config(BenchConfig *cfg) {
  memset(cfg, 0, sizeof(*cfg));
  cfg->kernel = "fma";
  cfg->mode = "1core";
  cfg->warmup = 5;
  cfg->repeats = 20;
  cfg->min_seconds = 0.20;
  cfg->vec_len = 0;
  cfg->m = 1024; cfg->n = 1024; cfg->k = 1024;
  cfg->block = 64;
}

static int parse_int(const char *s, int *out) {
  char *end = NULL;
  long v = strtol(s, &end, 10);
  if (!end || *end != '\0') return -1;
  if (v < -2147483647L || v > 2147483647L) return -1;
  *out = (int)v;
  return 0;
}

static int parse_size(const char *s, size_t *out) {
  char *end = NULL;
  unsigned long long v = strtoull(s, &end, 10);
  if (!end || *end != '\0') return -1;
  *out = (size_t)v;
  return 0;
}

static int parse_double(const char *s, double *out) {
  char *end = NULL;
  double v = strtod(s, &end);
  if (!end || *end != '\0') return -1;
  *out = v;
  return 0;
}

static void csv_path(char *buf, size_t cap) {
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  time_t t = ts.tv_sec;
  struct tm tmv;
  localtime_r(&t, &tmv);
  char stamp[64];
  strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tmv);
  const long ms = ts.tv_nsec / 1000000L;
  snprintf(buf, cap, "sprints/sprint1/results/sprint1-%s.%03ld-pid%d.csv",
           stamp, ms, (int)getpid());
}

static void cpu_ids_to_string(const int *cpus, int count, char *buf, size_t cap) {
  if (cap == 0) return;
  buf[0] = '\0';
  size_t used = 0;
  for (int i = 0; i < count; i++) {
    char tmp[32];
    int n = snprintf(tmp, sizeof(tmp), "%s%d", (i == 0 ? "" : ","), cpus[i]);
    if (n < 0) break;
    if (used + (size_t)n + 1 > cap) break;
    memcpy(buf + used, tmp, (size_t)n);
    used += (size_t)n;
    buf[used] = '\0';
  }
}

int main(int argc, char **argv) {
  BenchConfig cfg;
  default_config(&cfg);

  for (int i = 1; i < argc; i++) {
    if (streq(argv[i], "--help") || streq(argv[i], "-h")) { usage(argv[0]); return 0; }
    if (i + 1 >= argc) { usage(argv[0]); return 2; }

    if (streq(argv[i], "--kernel")) { cfg.kernel = argv[++i]; continue; }
    if (streq(argv[i], "--mode")) { cfg.mode = argv[++i]; continue; }
    if (streq(argv[i], "--warmup")) { if (parse_int(argv[++i], &cfg.warmup)) return 2; continue; }
    if (streq(argv[i], "--repeats")) { if (parse_int(argv[++i], &cfg.repeats)) return 2; continue; }
    if (streq(argv[i], "--seconds")) { if (parse_double(argv[++i], &cfg.min_seconds)) return 2; continue; }
    if (streq(argv[i], "--vec-len")) { if (parse_size(argv[++i], &cfg.vec_len)) return 2; continue; }
    if (streq(argv[i], "--m")) { if (parse_int(argv[++i], &cfg.m)) return 2; continue; }
    if (streq(argv[i], "--n")) { if (parse_int(argv[++i], &cfg.n)) return 2; continue; }
    if (streq(argv[i], "--k")) { if (parse_int(argv[++i], &cfg.k)) return 2; continue; }
    if (streq(argv[i], "--block")) { if (parse_int(argv[++i], &cfg.block)) return 2; continue; }

    fprintf(stderr, "unknown arg: %s\n", argv[i]);
    usage(argv[0]);
    return 2;
  }

  if (!(streq(cfg.kernel, "fma") || streq(cfg.kernel, "bmm"))) {
    fprintf(stderr, "invalid --kernel\n");
    return 2;
  }
  if (!(streq(cfg.mode, "1core") || streq(cfg.mode, "allcore") || streq(cfg.mode, "allthread"))) {
    fprintf(stderr, "invalid --mode\n");
    return 2;
  }
  if (cfg.warmup < 0 || cfg.repeats < 1 || cfg.min_seconds <= 0.0) {
    fprintf(stderr, "invalid warmup/repeats/seconds\n");
    return 2;
  }

  CpuInfo info = cpu_info_detect();
  int threads = 1;
  int aff_rc = 0;
  int cpus[256];
  int cpu_count = 0;
  char cpu_ids[1024];
  cpu_ids[0] = '\0';
  if (streq(cfg.mode, "1core")) { threads = 1; aff_rc = set_affinity_1core(); }
  else if (streq(cfg.mode, "allthread")) { threads = info.logical_cpus; aff_rc = set_affinity_allthread(); }
  else { aff_rc = set_affinity_allcore(&threads); }

  if (streq(cfg.mode, "1core")) cpu_count = get_cpu_list_1core(cpus, (int)(sizeof(cpus)/sizeof(cpus[0])));
  else if (streq(cfg.mode, "allthread")) cpu_count = get_cpu_list_allthread(cpus, (int)(sizeof(cpus)/sizeof(cpus[0])));
  else cpu_count = get_cpu_list_allcore(cpus, (int)(sizeof(cpus)/sizeof(cpus[0])));
  cpu_ids_to_string(cpus, cpu_count, cpu_ids, sizeof(cpu_ids));

  if (aff_rc != 0) {
    fprintf(stderr, "warning: failed to set CPU affinity (errno=%d)\n", errno);
  }

  fprintf(stdout, "cpu_set(%s) = [%s]\n", cfg.mode, cpu_ids);

  char out_path[256];
  csv_path(out_path, sizeof(out_path));
  if (write_csv_header_if_needed(out_path) != 0) {
    fprintf(stderr, "failed to write csv header: %s\n", out_path);
    return 1;
  }

  // Warmup (not recorded)
  for (int i = 0; i < cfg.warmup; i++) {
    double gflops = 0.0;
    int iters = 0;
    double flops_total = 0.0;
    if (streq(cfg.kernel, "fma")) (void)kernel_fma_run(&cfg, threads, cfg.min_seconds, &gflops, &iters, &flops_total);
    else (void)kernel_bmm_run(&cfg, threads, cfg.min_seconds, &gflops, &iters, &flops_total);
  }

  for (int r = 0; r < cfg.repeats; r++) {
    double gflops = 0.0;
    double seconds = 0.0;
    int iters = 0;
    double flops_total = 0.0;
    if (streq(cfg.kernel, "fma")) seconds = kernel_fma_run(&cfg, threads, cfg.min_seconds, &gflops, &iters, &flops_total);
    else seconds = kernel_bmm_run(&cfg, threads, cfg.min_seconds, &gflops, &iters, &flops_total);

    if (append_csv_row(out_path,
                       cfg.kernel, cfg.mode, threads,
                       cfg.vec_len, cfg.m, cfg.n, cfg.k, cfg.block,
                       iters, flops_total, cpu_ids,
                       r, seconds, gflops) != 0) {
      fprintf(stderr, "failed to append csv row\n");
      return 1;
    }

    fprintf(stdout, "run %d/%d: %.6fs  %.3f GFLOP/s  iters=%d\n", r + 1, cfg.repeats, seconds, gflops, iters);
  }

  fprintf(stdout, "wrote %s\n", out_path);
  return 0;
}

