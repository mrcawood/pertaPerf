#include "engine.h"

#include "compute_bmm.h"
#include "host_info.h"
#include "json_writer.h"
#include "memory_stream.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void json_comma(JsonBuf *j, int *first) {
  if (!*first) json_putc(j, ',');
  *first = 0;
}

static void json_kv_string(JsonBuf *j, int *first, const char *k, const char *v) {
  json_comma(j, first);
  json_key(j, k);
  json_string(j, v);
}

static void json_kv_int(JsonBuf *j, int *first, const char *k, long long v) {
  json_comma(j, first);
  json_key(j, k);
  json_int(j, v);
}

static void json_kv_bool(JsonBuf *j, int *first, const char *k, int v) {
  json_comma(j, first);
  json_key(j, k);
  json_bool(j, v);
}

static void iso_timestamp(char *buf, size_t cap) {
  time_t t = time(NULL);
  struct tm tmv;
  gmtime_r(&t, &tmv);
  strftime(buf, cap, "%Y-%m-%dT%H:%M:%SZ", &tmv);
}

static int write_file(const char *path, const char *data, size_t len) {
  FILE *f = fopen(path, "w");
  if (!f) return -1;
  if (len && fwrite(data, 1, len, f) != len) { fclose(f); return -1; }
  fclose(f);
  return 0;
}

static void warnings_add(JsonBuf *j, int *warnings_first, const char *msg) {
  json_comma(j, warnings_first);
  json_string(j, msg);
}

static void json_write_compute_mode(JsonBuf *j, const ComputeModeResult *mr) {
  json_begin_object(j);
  int f = 1;
  json_kv_string(j, &f, "mode", mr->mode);
  json_kv_int(j, &f, "threads", mr->threads);
  json_kv_string(j, &f, "cpu_ids", mr->cpu_ids);
  json_kv_int(j, &f, "warmup", mr->warmup);
  json_kv_int(j, &f, "repeats", mr->repeats);
  json_comma(j, &f); json_key(j, "min_seconds"); json_number(j, mr->min_seconds);
  json_comma(j, &f); json_key(j, "problem"); json_begin_object(j);
  int pf = 1;
  json_kv_int(j, &pf, "m", mr->m);
  json_kv_int(j, &pf, "n", mr->n);
  json_kv_int(j, &pf, "k", mr->k);
  json_end_object(j);
  json_kv_int(j, &f, "block", mr->block);

  json_comma(j, &f);
  json_key(j, "runs");
  json_begin_array(j);
  for (int i = 0; i < mr->repeats; i++) {
    if (i) json_putc(j, ',');
    json_begin_object(j);
    int rf = 1;
    json_comma(j, &rf); json_key(j, "seconds"); json_number(j, mr->runs[i].seconds);
    json_kv_int(j, &rf, "iters", mr->runs[i].iters);
    json_comma(j, &rf); json_key(j, "flops_total"); json_number(j, mr->runs[i].flops_total);
    json_comma(j, &rf); json_key(j, "gflops"); json_number(j, mr->runs[i].gflops);
    json_end_object(j);
  }
  json_end_array(j);

  json_comma(j, &f);
  json_key(j, "summary");
  json_begin_object(j);
  int sf = 1;
  json_comma(j, &sf); json_key(j, "median_gflops"); json_number(j, mr->median_gflops);
  json_comma(j, &sf); json_key(j, "iqr_gflops"); json_number(j, mr->iqr_gflops);
  json_comma(j, &sf); json_key(j, "min_gflops"); json_number(j, mr->min_gflops);
  json_comma(j, &sf); json_key(j, "max_gflops"); json_number(j, mr->max_gflops);
  json_comma(j, &sf); json_key(j, "mean_gflops"); json_number(j, mr->mean_gflops);
  json_comma(j, &sf); json_key(j, "cv_gflops"); json_number(j, mr->cv_gflops);
  json_end_object(j);

  json_end_object(j);
}

int engine_run(const EngineConfig *cfg, EngineExit *out_exit) {
  if (!cfg || !out_exit) return -1;
  out_exit->exit_code = 0;

  HostInfo host;
  host_info_collect(&host);

  char ts[64];
  iso_timestamp(ts, sizeof(ts));

  ComputeResult compute = {0};
  int compute_ok = 0;
  int affinity_failed = 0;
  if (!cfg->memory_only) {
    if (compute_run_bmm(cfg, &compute, &affinity_failed) == 0) compute_ok = 1;
    else compute_ok = 0;
  }

  MemoryResult memory = {0};
  int memory_ok = 0;
  int alloc_clamped = 0;
  int memory_affinity_failed = 0;
  if (!cfg->compute_only) {
    if (memory_run_stream(cfg, (unsigned long long)host.mem_total_bytes, &memory, &alloc_clamped, &memory_affinity_failed) == 0) memory_ok = 1;
    else memory_ok = 0;
  }

  JsonBuf j;
  json_init(&j);

  // Minimal skeleton JSON with required top-level sections.
  json_begin_object(&j);
  int top_first = 1;

  json_comma(&j, &top_first);
  json_key(&j, "tool");
  json_begin_object(&j);
  int tool_first = 1;
  json_kv_string(&j, &tool_first, "name", PORTAPERF_TOOL_NAME);
  json_kv_string(&j, &tool_first, "version", PORTAPERF_TOOL_VERSION);
  json_end_object(&j);

  json_comma(&j, &top_first);
  json_key(&j, "methodology");
  json_begin_object(&j);
  int meth_first = 1;
  json_kv_string(&j, &meth_first, "methodology_version", PORTAPERF_METHODOLOGY_VERSION);
  json_kv_bool(&j, &meth_first, "compute_enabled", !cfg->memory_only);
  json_kv_bool(&j, &meth_first, "memory_enabled", !cfg->compute_only);
  // Locked defaults (v0).
  json_comma(&j, &meth_first);
  json_key(&j, "compute_defaults");
  json_begin_object(&j);
  int cdf = 1;
  json_kv_string(&j, &cdf, "kernel", "bmm");
  json_kv_int(&j, &cdf, "m", cfg->m);
  json_kv_int(&j, &cdf, "n", cfg->n);
  json_kv_int(&j, &cdf, "k", cfg->k);
  json_kv_int(&j, &cdf, "block", cfg->block);
  json_kv_int(&j, &cdf, "warmup", cfg->warmup);
  json_kv_int(&j, &cdf, "repeats", cfg->repeats);
  json_comma(&j, &cdf); json_key(&j, "min_seconds"); json_number(&j, cfg->seconds);
  json_kv_string(&j, &cdf, "point_estimate", "median_gflops");
  json_end_object(&j);
  json_end_object(&j);

  json_comma(&j, &top_first);
  json_key(&j, "host");
  json_begin_object(&j);
  int host_first = 1;
  json_kv_string(&j, &host_first, "timestamp_utc", ts);
  json_kv_string(&j, &host_first, "hostname", host.hostname[0] ? host.hostname : NULL);
  json_kv_string(&j, &host_first, "os_kernel", host.os_kernel[0] ? host.os_kernel : NULL);
  json_kv_string(&j, &host_first, "arch", host.arch[0] ? host.arch : NULL);
  json_kv_string(&j, &host_first, "cpu_model", host.cpu_model[0] ? host.cpu_model : NULL);
  json_kv_int(&j, &host_first, "logical_cpus", host.logical_cpus);
  json_kv_int(&j, &host_first, "physical_cores", host.physical_cores);
  json_kv_int(&j, &host_first, "sockets", host.sockets);
  json_kv_int(&j, &host_first, "page_size_bytes", host.page_size);
  json_kv_int(&j, &host_first, "mem_total_bytes", (long long)host.mem_total_bytes);
  json_kv_string(&j, &host_first, "cpu_governor", host.governor[0] ? host.governor : NULL);
  json_kv_string(&j, &host_first, "cpu_epp", host.epp[0] ? host.epp : NULL);
  json_end_object(&j);

  json_comma(&j, &top_first);
  json_key(&j, "compute");
  if (cfg->memory_only) {
    json_null(&j);
  } else if (!compute_ok) {
    json_begin_object(&j);
    int cf = 1;
    json_kv_bool(&j, &cf, "ok", 0);
    json_end_object(&j);
  } else {
    json_begin_object(&j);
    int cf = 1;
    json_kv_bool(&j, &cf, "ok", 1);
    json_comma(&j, &cf); json_key(&j, "modes"); json_begin_object(&j);
    int mf = 1;
    json_comma(&j, &mf); json_key(&j, "1core"); json_write_compute_mode(&j, &compute.mode_1core);
    json_comma(&j, &mf); json_key(&j, "allcore"); json_write_compute_mode(&j, &compute.mode_allcore);
    json_comma(&j, &mf); json_key(&j, "allthread"); json_write_compute_mode(&j, &compute.mode_allthread);
    json_end_object(&j);
    json_end_object(&j);
  }

  json_comma(&j, &top_first);
  json_key(&j, "memory");
  if (cfg->compute_only) {
    json_null(&j);
  } else if (!memory_ok) {
    json_begin_object(&j);
    int mf = 1;
    json_kv_bool(&j, &mf, "ok", 0);
    json_end_object(&j);
  } else {
    json_begin_object(&j);
    int mf = 1;
    json_kv_bool(&j, &mf, "ok", 1);
    json_kv_string(&j, &mf, "kernel", memory.kernel);
    json_kv_string(&j, &mf, "thread_policy", memory.thread_policy);
    json_kv_int(&j, &mf, "threads", memory.threads);
    json_kv_string(&j, &mf, "cpu_ids", memory.cpu_ids);
    json_kv_int(&j, &mf, "working_set_bytes", (long long)memory.working_set_bytes);
    json_kv_int(&j, &mf, "warmup", memory.warmup);
    json_kv_int(&j, &mf, "repeats", memory.repeats);
    json_comma(&j, &mf); json_key(&j, "min_seconds"); json_number(&j, memory.min_seconds);

    json_comma(&j, &mf);
    json_key(&j, "runs");
    json_begin_array(&j);
    for (int i = 0; i < memory.repeats; i++) {
      if (i) json_putc(&j, ',');
      json_begin_object(&j);
      int rf = 1;
      json_comma(&j, &rf); json_key(&j, "seconds"); json_number(&j, memory.runs[i].seconds);
      json_kv_int(&j, &rf, "iters", memory.runs[i].iters);
      json_comma(&j, &rf); json_key(&j, "bytes_moved"); json_number(&j, memory.runs[i].bytes_moved);
      json_comma(&j, &rf); json_key(&j, "bandwidth_gbps"); json_number(&j, memory.runs[i].bandwidth_gbps);
      json_end_object(&j);
    }
    json_end_array(&j);

    json_comma(&j, &mf);
    json_key(&j, "summary");
    json_begin_object(&j);
    int sf = 1;
    json_comma(&j, &sf); json_key(&j, "median_bandwidth_gbps"); json_number(&j, memory.median_bandwidth_gbps);
    json_comma(&j, &sf); json_key(&j, "iqr_bandwidth_gbps"); json_number(&j, memory.iqr_bandwidth_gbps);
    json_comma(&j, &sf); json_key(&j, "min_bandwidth_gbps"); json_number(&j, memory.min_bandwidth_gbps);
    json_comma(&j, &sf); json_key(&j, "max_bandwidth_gbps"); json_number(&j, memory.max_bandwidth_gbps);
    json_comma(&j, &sf); json_key(&j, "mean_bandwidth_gbps"); json_number(&j, memory.mean_bandwidth_gbps);
    json_comma(&j, &sf); json_key(&j, "cv_bandwidth_gbps"); json_number(&j, memory.cv_bandwidth_gbps);
    json_end_object(&j);

    json_end_object(&j);
  }

  json_comma(&j, &top_first);
  json_key(&j, "warnings");
  json_begin_array(&j);
  int warnings_first = 1;
  if (host.governor[0] && strcmp(host.governor, "performance") != 0) {
    warnings_add(&j, &warnings_first, "cpu_governor_not_performance");
  }
  if (!host.physical_cores) {
    warnings_add(&j, &warnings_first, "physical_core_count_unknown");
  }
  if (affinity_failed) {
    warnings_add(&j, &warnings_first, "affinity_setting_failed");
  }
  if (memory_affinity_failed) {
    warnings_add(&j, &warnings_first, "memory_affinity_setting_failed");
  }
  if (alloc_clamped) {
    warnings_add(&j, &warnings_first, "memory_working_set_clamped");
  }
  json_end_array(&j);

  json_comma(&j, &top_first);
  json_key(&j, "exit_status");
  json_begin_object(&j);
  int ex_first = 1;
  int success = 1;
  int partial = 0;
  if (!cfg->memory_only && !compute_ok) { success = 0; partial = 1; }
  if (!cfg->compute_only && !memory_ok) { success = 0; partial = 1; }
  json_kv_bool(&j, &ex_first, "success", success);
  json_kv_bool(&j, &ex_first, "partial", partial);
  json_end_object(&j);

  json_end_object(&j);

  if (!j.ok) {
    fprintf(stderr, "json build failed (oom)\n");
    out_exit->exit_code = 1;
    json_free(&j);
    return 1;
  }

  if (cfg->stdout_json) {
    fwrite(j.buf, 1, j.len, stdout);
    fputc('\n', stdout);
  }
  if (cfg->json_path) {
    if (write_file(cfg->json_path, j.buf, j.len) != 0) {
      fprintf(stderr, "failed to write json to %s (errno=%d)\n", cfg->json_path, errno);
      out_exit->exit_code = 1;
    }
  }

  // Minimal human summary for skeleton stage.
  fprintf(stdout, "%s %s | %s | CPU: %s | gov=%s epp=%s\n",
          PORTAPERF_TOOL_NAME,
          PORTAPERF_TOOL_VERSION,
          host.arch[0] ? host.arch : "?",
          host.cpu_model[0] ? host.cpu_model : "?",
          host.governor[0] ? host.governor : "?",
          host.epp[0] ? host.epp : "?");
  if (!cfg->memory_only && compute_ok) {
    fprintf(stdout, "compute bmm median GFLOP/s: 1core %.3f | allcore %.3f | allthread %.3f\n",
            compute.mode_1core.median_gflops,
            compute.mode_allcore.median_gflops,
            compute.mode_allthread.median_gflops);
  } else if (!cfg->memory_only) {
    fprintf(stdout, "compute: FAILED\n");
  } else {
    fprintf(stdout, "compute: skipped (--memory-only)\n");
  }
  if (!cfg->compute_only && memory_ok) {
    fprintf(stdout, "memory %s median GB/s: %.3f (%s thr=%d)\n",
            memory.kernel,
            memory.median_bandwidth_gbps,
            memory.thread_policy ? memory.thread_policy : "?",
            memory.threads);
  } else if (!cfg->compute_only) {
    fprintf(stdout, "memory: FAILED\n");
  } else {
    fprintf(stdout, "memory: skipped (--compute-only)\n");
  }

  json_free(&j);
  compute_result_free(&compute);
  memory_result_free(&memory);
  return 0;
}

