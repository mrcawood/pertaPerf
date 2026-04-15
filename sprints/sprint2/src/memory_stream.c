#include "memory_stream.h"

#include "cpu_affinity.h"
#include "stats.h"
#include "timeutil.h"

#include <errno.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static size_t read_cache_size_bytes(const char *path) {
  // sysfs uses strings like "24576K" or "24M"
  FILE *f = fopen(path, "r");
  if (!f) return 0;
  char buf[64] = {0};
  if (!fgets(buf, sizeof(buf), f)) { fclose(f); return 0; }
  fclose(f);
  char *end = NULL;
  long long v = strtoll(buf, &end, 10);
  if (v <= 0) return 0;
  while (end && (*end == ' ' || *end == '\t')) end++;
  long long mult = 1;
  if (end && (*end == 'K' || *end == 'k')) mult = 1024LL;
  else if (end && (*end == 'M' || *end == 'm')) mult = 1024LL * 1024LL;
  else if (end && (*end == 'G' || *end == 'g')) mult = 1024LL * 1024LL * 1024LL;
  long long out = v * mult;
  return out > 0 ? (size_t)out : 0;
}

static size_t detect_llc_bytes(void) {
  // Best-effort: common LLC index is 3, but may vary.
  size_t b = read_cache_size_bytes("/sys/devices/system/cpu/cpu0/cache/index3/size");
  if (b) return b;
  // fallback: try index2
  b = read_cache_size_bytes("/sys/devices/system/cpu/cpu0/cache/index2/size");
  return b;
}

static size_t clamp_size(size_t v, size_t lo, size_t hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

static void *xmalloc(size_t n) {
  void *p = NULL;
  // alignment helps but isn't mandatory; keep simple.
  p = malloc(n);
  if (!p) {
    fprintf(stderr, "malloc(%zu) failed\n", n);
    abort();
  }
  return p;
}

static double run_triad_passes(double *a, const double *b, const double *c, size_t n,
                               double scalar, int passes,
                               double min_seconds, int *out_iters, double *out_bytes_moved) {
  int iters = passes > 0 ? passes : 1;
  double seconds = 0.0;

  // Each element: read b + read c + write a => 24 bytes for double.
  const double bytes_per_pass = (double)n * 24.0;

  while (1) {
    double t0 = now_seconds_monotonic_raw();
    for (int it = 0; it < iters; it++) {
      #pragma omp parallel for schedule(static)
      for (size_t i = 0; i < n; i++) {
        a[i] = b[i] + scalar * c[i];
      }
    }
    double t1 = now_seconds_monotonic_raw();
    seconds = t1 - t0;
    if (seconds >= min_seconds) break;
    if (iters > (1 << 26)) break;
    iters *= 2;
  }

  if (out_iters) *out_iters = iters;
  if (out_bytes_moved) *out_bytes_moved = bytes_per_pass * (double)iters;
  return seconds;
}

void memory_result_free(MemoryResult *r) {
  if (!r) return;
  free(r->runs);
  memset(r, 0, sizeof(*r));
}

int memory_run_stream(const EngineConfig *cfg,
                      unsigned long long mem_total_bytes,
                      MemoryResult *out,
                      int *out_alloc_clamped,
                      int *out_affinity_failed) {
  if (!cfg || !out || !out_alloc_clamped || !out_affinity_failed) return -1;
  memset(out, 0, sizeof(*out));
  *out_alloc_clamped = 0;
  *out_affinity_failed = 0;

  out->kernel = "triad";
  out->thread_policy = "allcore";
  out->warmup = cfg->warmup;
  out->repeats = cfg->repeats;
  out->min_seconds = cfg->seconds;

  // Choose working set size:
  // - Default: 8x LLC if detectable, else 512 MiB
  // - Clamp to [64 MiB, min(mem_total/4, 2048 MiB)] to avoid absurd allocations.
  size_t llc = detect_llc_bytes();
  size_t default_ws = llc ? (llc * 8) : (size_t)512 * 1024 * 1024;
  size_t requested = cfg->memory_bytes ? cfg->memory_bytes : default_ws;

  size_t hi = (size_t)2 * 1024 * 1024 * 1024ULL;
  if (mem_total_bytes) {
    unsigned long long q = mem_total_bytes / 4ULL;
    if (q > 0 && q < (unsigned long long)hi) hi = (size_t)q;
  }
  size_t lo = (size_t)64 * 1024 * 1024;
  size_t effective = clamp_size(requested, lo, hi);
  if (effective != requested) *out_alloc_clamped = 1;

  // We need 3 arrays of doubles. Divide working set across them.
  size_t bytes_per_array = effective / 3;
  bytes_per_array = (bytes_per_array / 64) * 64; // align size
  if (bytes_per_array < (size_t)16 * 1024 * 1024) bytes_per_array = (size_t)16 * 1024 * 1024;
  out->working_set_bytes = bytes_per_array * 3;

  size_t n = bytes_per_array / sizeof(double);
  double *a = (double *)xmalloc(n * sizeof(double));
  double *b = (double *)xmalloc(n * sizeof(double));
  double *c = (double *)xmalloc(n * sizeof(double));

  for (size_t i = 0; i < n; i++) {
    a[i] = 0.0;
    b[i] = 1.0 + (double)(i & 7) * 1e-3;
    c[i] = 2.0 + (double)(i & 3) * 1e-3;
  }

  omp_set_dynamic(0);
  // Explicit, auditable affinity: use all physical cores (one logical CPU per core).
  int cpus[256];
  int cpu_count = cpu_list_allcore(cpus, (int)(sizeof(cpus) / sizeof(cpus[0])));
  if (cpu_count <= 0) {
    // fallback to CPU0 only (still explicit)
    cpus[0] = 0;
    cpu_count = 1;
    *out_affinity_failed = 1;
  }
  out->threads = cpu_count;
  cpu_ids_to_string(cpus, cpu_count, out->cpu_ids, sizeof(out->cpu_ids));
  if (set_affinity_from_list(cpus, cpu_count) != 0) *out_affinity_failed = 1;
  omp_set_num_threads(out->threads);

  const double scalar = 3.0;

  // Warmup
  for (int w = 0; w < cfg->warmup; w++) {
    int iters = 0;
    double bytes_moved = 0.0;
    (void)run_triad_passes(a, b, c, n, scalar, 1, cfg->seconds, &iters, &bytes_moved);
  }

  out->runs = (MemoryRun *)calloc((size_t)cfg->repeats, sizeof(MemoryRun));
  if (!out->runs) return -1;

  for (int r = 0; r < cfg->repeats; r++) {
    int iters = 0;
    double bytes_moved = 0.0;
    double sec = run_triad_passes(a, b, c, n, scalar, 1, cfg->seconds, &iters, &bytes_moved);
    double gbps = (sec > 0.0) ? (bytes_moved / sec / 1e9) : 0.0;
    out->runs[r] = (MemoryRun){
      .seconds = sec,
      .iters = iters,
      .bytes_moved = bytes_moved,
      .bandwidth_gbps = gbps,
    };
  }

  double *xs = (double *)calloc((size_t)cfg->repeats, sizeof(double));
  if (!xs) return -1;
  for (int i = 0; i < cfg->repeats; i++) xs[i] = out->runs[i].bandwidth_gbps;
  Stats st;
  if (stats_compute(xs, cfg->repeats, &st) != 0) { free(xs); return -1; }
  free(xs);

  out->median_bandwidth_gbps = st.median;
  out->iqr_bandwidth_gbps = st.q3 - st.q1;
  out->min_bandwidth_gbps = st.min;
  out->max_bandwidth_gbps = st.max;
  out->mean_bandwidth_gbps = st.mean;
  out->cv_bandwidth_gbps = st.cv;

  // prevent dead-code removal
  double chk = 0.0;
  for (size_t i = 0; i < n; i += (n / 1024 + 1)) chk += a[i];
  static volatile double sink = 0.0;
  sink += chk * 1e-30;

  free(a); free(b); free(c);
  return 0;
}

