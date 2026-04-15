#pragma once

#include <stddef.h>

typedef struct {
  char *buf;
  size_t len;
  size_t cap;
  int ok;
} JsonBuf;

void json_init(JsonBuf *j);
void json_free(JsonBuf *j);

void json_puts(JsonBuf *j, const char *s);
void json_putc(JsonBuf *j, char c);
void json_printf(JsonBuf *j, const char *fmt, ...);

void json_begin_object(JsonBuf *j);
void json_end_object(JsonBuf *j);
void json_begin_array(JsonBuf *j);
void json_end_array(JsonBuf *j);

void json_key(JsonBuf *j, const char *key);
void json_string(JsonBuf *j, const char *value);
void json_number(JsonBuf *j, double value);
void json_int(JsonBuf *j, long long value);
void json_bool(JsonBuf *j, int value);
void json_null(JsonBuf *j);

