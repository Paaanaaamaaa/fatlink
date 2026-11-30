#ifndef FATLINK_CLI_ARGS_H
#define FATLINK_CLI_ARGS_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
    int decode, size_only, help, version, have_seed;
    const char *out;
    const char *in_file;
    const char *base;
    char *positional;
    uint64_t mult;
    uint64_t seed;
} fl_args;

int fl_args_parse(int argc, char **argv, fl_args *a); /* 0 ok, -1 error (already reported) */
void fl_usage(FILE *f);

#endif
