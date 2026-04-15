#include "json_writer.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ensure(JsonBuf *j, size_t extra) {
  if (!j->ok) return;
  if (j->len + extra + 1 <= j->cap) return;
  size_t new_cap = j->cap ? j->cap : 4096;
  while (new_cap < j->len + extra + 1) new_cap *= 2;
  char *nb = (char *)realloc(j->buf, new_cap);
  if (!nb) { j->ok = 0; return; }
  j->buf = nb;
  j->cap = new_cap;
}

void json_init(JsonBuf *j) {
  j->buf = NULL;
  j->len = 0;
  j->cap = 0;
  j->ok = 1;
}

void json_free(JsonBuf *j) {
  free(j->buf);
  j->buf = NULL;
  j->len = 0;
  j->cap = 0;
  j->ok = 1;
}

void json_puts(JsonBuf *j, const char *s) {
  size_t n = strlen(s);
  ensure(j, n);
  if (!j->ok) return;
  memcpy(j->buf + j->len, s, n);
  j->len += n;
  j->buf[j->len] = '\0';
}

void json_putc(JsonBuf *j, char c) {
  ensure(j, 1);
  if (!j->ok) return;
  j->buf[j->len++] = c;
  j->buf[j->len] = '\0';
}

void json_printf(JsonBuf *j, const char *fmt, ...) {
  if (!j->ok) return;
  char tmp[512];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
  va_end(ap);
  if (n < 0) { j->ok = 0; return; }
  if ((size_t)n < sizeof(tmp)) {
    json_puts(j, tmp);
    return;
  }
  // Fallback for long formatting.
  char *dyn = (char *)malloc((size_t)n + 1);
  if (!dyn) { j->ok = 0; return; }
  va_start(ap, fmt);
  vsnprintf(dyn, (size_t)n + 1, fmt, ap);
  va_end(ap);
  json_puts(j, dyn);
  free(dyn);
}

static void json_escape_string(JsonBuf *j, const char *s) {
  json_putc(j, '"');
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    unsigned char c = *p;
    switch (c) {
      case '\"': json_puts(j, "\\\""); break;
      case '\\': json_puts(j, "\\\\"); break;
      case '\b': json_puts(j, "\\b"); break;
      case '\f': json_puts(j, "\\f"); break;
      case '\n': json_puts(j, "\\n"); break;
      case '\r': json_puts(j, "\\r"); break;
      case '\t': json_puts(j, "\\t"); break;
      default:
        if (c < 0x20) json_printf(j, "\\u%04x", (unsigned)c);
        else json_putc(j, (char)c);
        break;
    }
  }
  json_putc(j, '"');
}

void json_begin_object(JsonBuf *j) { json_putc(j, '{'); }
void json_end_object(JsonBuf *j) { json_putc(j, '}'); }
void json_begin_array(JsonBuf *j) { json_putc(j, '['); }
void json_end_array(JsonBuf *j) { json_putc(j, ']'); }

void json_key(JsonBuf *j, const char *key) {
  json_escape_string(j, key);
  json_putc(j, ':');
}

void json_string(JsonBuf *j, const char *value) {
  if (!value) { json_null(j); return; }
  json_escape_string(j, value);
}

void json_number(JsonBuf *j, double value) {
  // Enough precision for audit.
  json_printf(j, "%.12g", value);
}

void json_int(JsonBuf *j, long long value) {
  json_printf(j, "%lld", value);
}

void json_bool(JsonBuf *j, int value) {
  json_puts(j, value ? "true" : "false");
}

void json_null(JsonBuf *j) {
  json_puts(j, "null");
}

