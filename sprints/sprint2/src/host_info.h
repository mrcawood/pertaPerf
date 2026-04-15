#pragma once

#include <stddef.h>

typedef struct {
  char hostname[128];
  char os_kernel[256];
  char arch[64];
  char cpu_model[256];
  int logical_cpus;
  int physical_cores;
  int sockets;
  long page_size;
  unsigned long long mem_total_bytes;
  char governor[64];
  char epp[64];
} HostInfo;

int host_info_collect(HostInfo *out);
