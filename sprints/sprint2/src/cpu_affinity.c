#define _GNU_SOURCE

#include "cpu_affinity.h"

#include <errno.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int read_int_file(const char *path, int *out) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  long v = -1;
  int rc = fscanf(f, "%ld", &v);
  fclose(f);
  if (rc != 1) return -1;
  *out = (int)v;
  return 0;
}

static int cpu_is_online(int cpu) {
  // cpu0 may not have "online" file; treat as online.
  char path[256];
  snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/online", cpu);
  int v = 1;
  if (read_int_file(path, &v) == 0) return v == 1;
  return 1;
}

CpuInfo cpu_info_detect(void) {
  CpuInfo info = {0};
  info.logical_cpus = (int)sysconf(_SC_NPROCESSORS_ONLN);
  if (info.logical_cpus < 1) info.logical_cpus = 1;

  typedef struct { int pkg; int core; } Key;
  Key *keys = (Key *)calloc((size_t)info.logical_cpus, sizeof(Key));
  int key_count = 0;
  if (!keys) {
    info.physical_cores = 0;
    return info;
  }

  for (int cpu = 0; cpu < info.logical_cpus; cpu++) {
    if (!cpu_is_online(cpu)) continue;
    char p1[256], p2[256];
    int pkg = -1, core = -1;
    snprintf(p1, sizeof(p1), "/sys/devices/system/cpu/cpu%d/topology/physical_package_id", cpu);
    snprintf(p2, sizeof(p2), "/sys/devices/system/cpu/cpu%d/topology/core_id", cpu);
    if (read_int_file(p1, &pkg) != 0 || read_int_file(p2, &core) != 0) continue;

    int seen = 0;
    for (int i = 0; i < key_count; i++) {
      if (keys[i].pkg == pkg && keys[i].core == core) { seen = 1; break; }
    }
    if (!seen) keys[key_count++] = (Key){ .pkg = pkg, .core = core };
  }

  info.physical_cores = key_count;
  free(keys);
  return info;
}

int cpu_list_1core(int *out_cpus, int cap) {
  if (cap < 1) return 0;
  out_cpus[0] = 0;
  return 1;
}

int cpu_list_allthread(int *out_cpus, int cap) {
  int n = (int)sysconf(_SC_NPROCESSORS_ONLN);
  if (n < 1) n = 1;
  int count = n < cap ? n : cap;
  for (int i = 0; i < count; i++) out_cpus[i] = i;
  return count;
}

int cpu_list_allcore(int *out_cpus, int cap) {
  int n = (int)sysconf(_SC_NPROCESSORS_ONLN);
  if (n < 1) n = 1;

  typedef struct { int pkg; int core; int cpu; } CoreRep;
  CoreRep *reps = (CoreRep *)calloc((size_t)n, sizeof(CoreRep));
  int rep_count = 0;
  if (!reps) return 0;

  for (int cpu = 0; cpu < n; cpu++) {
    if (!cpu_is_online(cpu)) continue;
    char p1[256], p2[256];
    int pkg = -1, core = -1;
    snprintf(p1, sizeof(p1), "/sys/devices/system/cpu/cpu%d/topology/physical_package_id", cpu);
    snprintf(p2, sizeof(p2), "/sys/devices/system/cpu/cpu%d/topology/core_id", cpu);
    if (read_int_file(p1, &pkg) != 0 || read_int_file(p2, &core) != 0) continue;

    int seen = 0;
    for (int i = 0; i < rep_count; i++) {
      if (reps[i].pkg == pkg && reps[i].core == core) { seen = 1; break; }
    }
    if (!seen) reps[rep_count++] = (CoreRep){ .pkg = pkg, .core = core, .cpu = cpu };
  }

  for (int i = 0; i < rep_count; i++) {
    for (int j = i + 1; j < rep_count; j++) {
      if (reps[j].cpu < reps[i].cpu) {
        CoreRep tmp = reps[i];
        reps[i] = reps[j];
        reps[j] = tmp;
      }
    }
  }

  int count = rep_count < cap ? rep_count : cap;
  for (int i = 0; i < count; i++) out_cpus[i] = reps[i].cpu;
  free(reps);
  return count;
}

int set_affinity_from_list(const int *cpus, int count) {
  cpu_set_t set;
  CPU_ZERO(&set);
  for (int i = 0; i < count; i++) {
    if (cpus[i] >= 0) CPU_SET((unsigned)cpus[i], &set);
  }
  if (sched_setaffinity(0, sizeof(set), &set) != 0) return -1;
  return 0;
}

void cpu_ids_to_string(const int *cpus, int count, char *buf, size_t cap) {
  if (!buf || cap == 0) return;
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

