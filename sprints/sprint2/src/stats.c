#include "stats.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static int cmp_double(const void *a, const void *b) {
  double da = *(const double *)a;
  double db = *(const double *)b;
  return (da > db) - (da < db);
}

static double percentile_sorted(const double *xs, int n, double p) {
  if (n <= 0) return NAN;
  if (p <= 0.0) return xs[0];
  if (p >= 1.0) return xs[n - 1];
  double k = (double)(n - 1) * p;
  int f = (int)floor(k);
  int c = (int)ceil(k);
  if (f == c) return xs[f];
  double d0 = xs[f] * ((double)c - k);
  double d1 = xs[c] * (k - (double)f);
  return d0 + d1;
}

int stats_compute(const double *xs, int n, Stats *out) {
  if (!xs || !out || n <= 0) return -1;
  memset(out, 0, sizeof(*out));
  out->n = n;

  double sum = 0.0;
  for (int i = 0; i < n; i++) sum += xs[i];
  out->mean = sum / (double)n;

  double var = 0.0;
  for (int i = 0; i < n; i++) {
    double d = xs[i] - out->mean;
    var += d * d;
  }
  var /= (double)n;
  double stdev = sqrt(var);
  out->cv = (out->mean != 0.0) ? (stdev / out->mean * 100.0) : NAN;

  double *tmp = (double *)malloc((size_t)n * sizeof(double));
  if (!tmp) return -1;
  memcpy(tmp, xs, (size_t)n * sizeof(double));
  qsort(tmp, (size_t)n, sizeof(double), cmp_double);

  out->min = tmp[0];
  out->max = tmp[n - 1];
  out->median = percentile_sorted(tmp, n, 0.5);
  out->q1 = percentile_sorted(tmp, n, 0.25);
  out->q3 = percentile_sorted(tmp, n, 0.75);

  free(tmp);
  return 0;
}

