#ifndef FATLINK_INFLATE_H
#define FATLINK_INFLATE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "fatlink/entropy.h"
#include "fatlink/error.h"

/* Buffered output sink so multi-gigabyte links stream instead of living in RAM. */
typedef struct {
    FILE *f;
    unsigned char *buf;
    size_t len;
    int err;
} fl_sink;

fl_status fl_sink_open(fl_sink *s, FILE *f);
void fl_sink_put(fl_sink *s, const void *data, size_t n);
fl_status fl_sink_close(fl_sink *s);

/* Emit exactly n bytes of path + query padding. */
void fl_inflate(fl_sink *s, fl_rng *rng, uint64_t n);

#endif
