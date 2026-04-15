#define _GNU_SOURCE

#include "timeutil.h"

#include <time.h>

double now_seconds_monotonic_raw(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
  return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

