#ifndef FATLINK_CLI_ARGS_H
#define FATLINK_CLI_ARGS_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
    int decode;
    const char *out;
    const char *in_file;
    const char *base;
    char *positional;
    uint64_t mult;
} fl_args;

int fl_args_parse(int argc, char **argv, fl_args *a);
void fl_usage(FILE *f);

#endif
