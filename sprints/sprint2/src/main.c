#include "engine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *argv0) {
  fprintf(stdout,
          "%s: portable benchmark v0 engine\n"
          "\n"
          "usage:\n"
          "  %s [options]\n"
          "\n"
          "options:\n"
          "  --json <path>        write JSON result to file\n"
          "  --stdout-json        emit JSON to stdout\n"
          "  --compute-only       run compute benchmark only\n"
          "  --memory-only        run memory benchmark only\n"
          "  --warmup N           override warmup runs (default 3)\n"
          "  --repeats N          override repeats (default 10)\n"
          "  --seconds S          override min timed seconds per repeat (default 0.30)\n"
          "  --m M --n N --k K    override compute size (default 1536)\n"
          "  --block B            override compute block (default 64)\n"
          "  --memory-bytes BYTES override memory working set (default chosen by tool)\n"
          "  --help               show this help\n",
          argv0, argv0);
}

static int streq(const char *a, const char *b) { return strcmp(a, b) == 0; }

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

static void default_config(EngineConfig *cfg) {
  memset(cfg, 0, sizeof(*cfg));
  cfg->warmup = 3;
  cfg->repeats = 10;
  cfg->seconds = 0.30;
  cfg->m = 1536;
  cfg->n = 1536;
  cfg->k = 1536;
  cfg->block = 64;
  cfg->memory_bytes = 0;
}

int main(int argc, char **argv) {
  EngineConfig cfg;
  default_config(&cfg);

  for (int i = 1; i < argc; i++) {
    if (streq(argv[i], "--help") || streq(argv[i], "-h")) { usage(argv[0]); return 0; }

    if (streq(argv[i], "--stdout-json")) { cfg.stdout_json = 1; continue; }
    if (streq(argv[i], "--compute-only")) { cfg.compute_only = 1; continue; }
    if (streq(argv[i], "--memory-only")) { cfg.memory_only = 1; continue; }

    if (i + 1 >= argc) { fprintf(stderr, "missing value for %s\n", argv[i]); return 2; }
    if (streq(argv[i], "--json")) { cfg.json_path = argv[++i]; continue; }
    if (streq(argv[i], "--warmup")) { if (parse_int(argv[++i], &cfg.warmup)) return 2; continue; }
    if (streq(argv[i], "--repeats")) { if (parse_int(argv[++i], &cfg.repeats)) return 2; continue; }
    if (streq(argv[i], "--seconds")) { if (parse_double(argv[++i], &cfg.seconds)) return 2; continue; }
    if (streq(argv[i], "--m")) { if (parse_int(argv[++i], &cfg.m)) return 2; continue; }
    if (streq(argv[i], "--n")) { if (parse_int(argv[++i], &cfg.n)) return 2; continue; }
    if (streq(argv[i], "--k")) { if (parse_int(argv[++i], &cfg.k)) return 2; continue; }
    if (streq(argv[i], "--block")) { if (parse_int(argv[++i], &cfg.block)) return 2; continue; }
    if (streq(argv[i], "--memory-bytes")) { if (parse_size(argv[++i], &cfg.memory_bytes)) return 2; continue; }

    fprintf(stderr, "unknown arg: %s\n", argv[i]);
    return 2;
  }

  if (cfg.compute_only && cfg.memory_only) {
    fprintf(stderr, "invalid: cannot set both --compute-only and --memory-only\n");
    return 2;
  }
  if (cfg.warmup < 0 || cfg.repeats < 1 || cfg.seconds <= 0.0) {
    fprintf(stderr, "invalid warmup/repeats/seconds\n");
    return 2;
  }

  EngineExit ex = {0};
  int rc = engine_run(&cfg, &ex);
  if (rc != 0) return rc;
  return ex.exit_code;
}

