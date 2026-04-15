#define _GNU_SOURCE

#include "host_info.h"

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <unistd.h>

static void safe_copy(char *dst, size_t cap, const char *src) {
  if (!dst || cap == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  // Truncation is acceptable for metadata fields; avoid format-truncation warnings.
  size_t n = strlen(src);
  if (n >= cap) n = cap - 1;
  memcpy(dst, src, n);
  dst[n] = '\0';
}

static int read_line_file(const char *path, char *dst, size_t cap) {
  FILE *f = fopen(path, "r");
  if (!f) return -1;
  if (!fgets(dst, (int)cap, f)) { fclose(f); return -1; }
  fclose(f);
  size_t n = strlen(dst);
  while (n > 0 && (dst[n - 1] == '\n' || dst[n - 1] == '\r')) dst[--n] = '\0';
  return 0;
}

static int cpu_model_from_proc(char *dst, size_t cap) {
  FILE *f = fopen("/proc/cpuinfo", "r");
  if (!f) return -1;
  char line[512];
  while (fgets(line, sizeof(line), f)) {
    const char *k = "model name";
    if (strncmp(line, k, strlen(k)) == 0) {
      const char *colon = strchr(line, ':');
      if (!colon) continue;
      const char *val = colon + 1;
      while (*val == ' ' || *val == '\t') val++;
      safe_copy(dst, cap, val);
      size_t n = strlen(dst);
      while (n > 0 && (dst[n - 1] == '\n' || dst[n - 1] == '\r')) dst[--n] = '\0';
      fclose(f);
      return 0;
    }
  }
  fclose(f);
  return -1;
}

int host_info_collect(HostInfo *out) {
  if (!out) return -1;
  memset(out, 0, sizeof(*out));

  if (gethostname(out->hostname, sizeof(out->hostname)) != 0) safe_copy(out->hostname, sizeof(out->hostname), "");

  struct utsname u;
  if (uname(&u) == 0) {
    snprintf(out->os_kernel, sizeof(out->os_kernel), "%s %s %s", u.sysname, u.release, u.version);
    safe_copy(out->arch, sizeof(out->arch), u.machine);
  }

  if (cpu_model_from_proc(out->cpu_model, sizeof(out->cpu_model)) != 0) safe_copy(out->cpu_model, sizeof(out->cpu_model), "");

  out->logical_cpus = (int)sysconf(_SC_NPROCESSORS_ONLN);
  if (out->logical_cpus < 1) out->logical_cpus = 1;

  out->page_size = sysconf(_SC_PAGESIZE);

  struct sysinfo si;
  if (sysinfo(&si) == 0) out->mem_total_bytes = (unsigned long long)si.totalram * (unsigned long long)si.mem_unit;

  // Reuse Sprint-1 style sysfs reads for governor/EPP when available.
  char tmp[128];
  if (read_line_file("/sys/devices/system/cpu/cpufreq/policy0/scaling_governor", tmp, sizeof(tmp)) == 0)
    safe_copy(out->governor, sizeof(out->governor), tmp);
  if (read_line_file("/sys/devices/system/cpu/cpufreq/policy0/energy_performance_preference", tmp, sizeof(tmp)) == 0)
    safe_copy(out->epp, sizeof(out->epp), tmp);

  // Physical cores / sockets: cheap approximation via sysfs topology.
  // We count unique (physical_package_id, core_id) and unique physical_package_id for online CPUs.
  // If this fails, these fields remain 0 and can be warned on.
  int max_cpus = out->logical_cpus;
  typedef struct { int pkg; int core; } Key;
  Key keys[512];
  int key_n = 0;
  int pkgs[64];
  int pkg_n = 0;

  for (int cpu = 0; cpu < max_cpus && cpu < 512; cpu++) {
    char p_pkg[256], p_core[256];
    int pkg = -1, core = -1;
    snprintf(p_pkg, sizeof(p_pkg), "/sys/devices/system/cpu/cpu%d/topology/physical_package_id", cpu);
    snprintf(p_core, sizeof(p_core), "/sys/devices/system/cpu/cpu%d/topology/core_id", cpu);
    if (read_line_file(p_pkg, tmp, sizeof(tmp)) != 0) continue;
    pkg = atoi(tmp);
    if (read_line_file(p_core, tmp, sizeof(tmp)) != 0) continue;
    core = atoi(tmp);
    int seen = 0;
    for (int i = 0; i < key_n; i++) if (keys[i].pkg == pkg && keys[i].core == core) { seen = 1; break; }
    if (!seen && key_n < (int)(sizeof(keys)/sizeof(keys[0]))) keys[key_n++] = (Key){pkg, core};
    seen = 0;
    for (int i = 0; i < pkg_n; i++) if (pkgs[i] == pkg) { seen = 1; break; }
    if (!seen && pkg_n < (int)(sizeof(pkgs)/sizeof(pkgs[0]))) pkgs[pkg_n++] = pkg;
  }
  out->physical_cores = key_n;
  out->sockets = pkg_n;

  return 0;
}

