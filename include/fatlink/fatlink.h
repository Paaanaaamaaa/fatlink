#ifndef FATLINK_H
#define FATLINK_H

#include <stdint.h>
#include <stdio.h>
#include "fatlink/error.h"

#define FL_VERSION "1.0.0"
#define FL_MAX_MULT 10000000000ULL
#define FL_MAX_URL (1u << 20)
#define FL_DEFAULT_BASE "https://fatlink.example"

typedef struct {
    const char *base;
    uint64_t mult;
    uint64_t seed;
} fl_opts;

fl_status fl_parse_mult(const char *s, uint64_t *out);

fl_status fl_encode_size(const char *url, const fl_opts *o, uint64_t *total);

fl_status fl_encode(const char *url, const fl_opts *o, FILE *out);

fl_status fl_decode(FILE *in, char **url_out);

#endif
