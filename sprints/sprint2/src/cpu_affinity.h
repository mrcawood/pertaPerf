#pragma once

#include <stddef.h>

typedef struct {
  int logical_cpus;
  int physical_cores;
} CpuInfo;

CpuInfo cpu_info_detect(void);

// Returns count written.
int cpu_list_1core(int *out_cpus, int cap);
int cpu_list_allthread(int *out_cpus, int cap);
int cpu_list_allcore(int *out_cpus, int cap);

// Affinity setters. Return 0 on success, -1 on failure.
int set_affinity_from_list(const int *cpus, int count);

// Utility for audit strings like "0,2,4".
void cpu_ids_to_string(const int *cpus, int count, char *buf, size_t cap);

