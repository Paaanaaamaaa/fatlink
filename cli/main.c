#include "args.h"
#include "fatlink/entropy.h"
#include "fatlink/fatlink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(fl_status st)
{
    fprintf(stderr, "fatlink: %s\n", fl_strerror(st));
    return 1;
}

static int do_encode(const fl_args *a)
{
    fl_opts o;
    fl_status st;
    FILE *out = stdout;

    if (!a->positional) {
        fprintf(stderr, "fatlink: missing URL\n");
        fl_usage(stderr);
        return 2;
    }
    o.base = a->base;
    o.mult = a->mult;
    o.seed = fl_seed_from_system();

    if (a->out) {
        out = fopen(a->out, "wb");
        if (!out) {
            perror(a->out);
            return 1;
        }
    }

    st = fl_encode(a->positional, &o, out);
    if (st == FL_OK && !a->out)
        fputc('\n', out);
    if (a->out) {
        if (fclose(out) != 0 && st == FL_OK)
            st = FL_ERR_IO;
    } else if (fflush(out) != 0 && st == FL_OK) {
        st = FL_ERR_IO;
    }
    return st ? fail(st) : 0;
}

static int do_decode(const fl_args *a)
{
    FILE *in;
    char *url = NULL;
    fl_status st;

    if (a->in_file) {
        in = fopen(a->in_file, "rb");
        if (!in) {
            perror(a->in_file);
            return 1;
        }
    } else if (a->positional) {
        in = fmemopen(a->positional, strlen(a->positional), "r");
        if (!in) {
            fprintf(stderr, "fatlink: empty or unreadable input\n");
            return 1;
        }
    } else {
        fprintf(stderr, "fatlink: nothing to decode\n");
        fl_usage(stderr);
        return 2;
    }

    st = fl_decode(in, &url);
    fclose(in);
    if (st)
        return fail(st);

    puts(url);
    free(url);
    return 0;
}

int main(int argc, char **argv)
{
    fl_args a;

    if (fl_args_parse(argc, argv, &a) != 0) {
        fl_usage(stderr);
        return 2;
    }
    return a.decode ? do_decode(&a) : do_encode(&a);
}
