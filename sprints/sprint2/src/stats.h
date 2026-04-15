#pragma once

typedef struct {
  int n;
  double mean;
  double median;
  double q1;
  double q3;
  double min;
  double max;
  double cv;     // percent
} Stats;

// Computes stats over xs[0..n). Returns 0 on success, -1 on invalid input.
int stats_compute(const double *xs, int n, Stats *out);

