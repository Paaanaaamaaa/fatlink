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
    const char *base;   /* prefix of the fat link, must not contain '~' */
    uint64_t mult;      /* output length = strlen(url) * mult (at least the minimum header) */
    uint64_t seed;      /* padding RNG seed; does not affect decoding */
} fl_opts;

/* "200", "4000x", "10k", "5m", "10g" -> 1..FL_MAX_MULT */
fl_status fl_parse_mult(const char *s, uint64_t *out);

/* Exact number of bytes fl_encode will write. */
fl_status fl_encode_size(const char *url, const fl_opts *o, uint64_t *total);

/* Streams the fat link to out. */
fl_status fl_encode(const char *url, const fl_opts *o, FILE *out);

/* Reads a stream, finds the payload, verifies CRC, returns malloc'd URL. */
fl_status fl_decode(FILE *in, char **url_out);

#endif
