#include "args.h"
#include "fatlink/entropy.h"
#include "fatlink/fatlink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TTY_LIMIT 65536u

static int fail(fl_status st)
{
    fprintf(stderr, "fatlink: %s\n", fl_strerror(st));
    return 1;
}

static int do_encode(const fl_args *a)
{
    fl_opts o;
    uint64_t total;
    fl_status st;
    FILE *out = stdout;
    int tty = 0;

    if (!a->positional) {
        fprintf(stderr, "fatlink: missing URL\n");
        fl_usage(stderr);
        return 2;
    }
    o.base = a->base;
    o.mult = a->mult;
    o.seed = a->have_seed ? a->seed : fl_seed_from_system();

    st = fl_encode_size(a->positional, &o, &total);
    if (st) return fail(st);

    if (a->size_only) {
        printf("%llu\n", (unsigned long long)total);
        return 0;
    }

    if (a->out) {
        out = fopen(a->out, "wb");
        if (!out) { perror(a->out); return 1; }
    } else if (isatty(STDOUT_FILENO)) {
        tty = 1;
        if (total > TTY_LIMIT) {
            fprintf(stderr,
                    "fatlink: refusing to print %llu bytes to a terminal.\n"
                    "         use -o FILE or pipe it somewhere.\n",
                    (unsigned long long)total);
            return 1;
        }
    }

    st = fl_encode(a->positional, &o, out);
    if (st == FL_OK && tty) fputc('\n', out);
    if (a->out) {
        if (fclose(out) != 0 && st == FL_OK) st = FL_ERR_IO;
    } else if (fflush(out) != 0 && st == FL_OK) {
        st = FL_ERR_IO;
    }
    return st ? fail(st) : 0;
}

static int do_decode(const fl_args *a)
{
    FILE *in = stdin;
    int own = 0;
    char *url = NULL;
    fl_status st;

    if (a->in_file) {
        in = fopen(a->in_file, "rb");
        if (!in) { perror(a->in_file); return 1; }
        own = 1;
    } else if (a->positional && strcmp(a->positional, "-") != 0) {
        size_t n = strlen(a->positional);
        in = fmemopen(a->positional, n, "r");
        if (!in) { fprintf(stderr, "fatlink: empty or unreadable input\n"); return 1; }
        own = 1;
    }

    st = fl_decode(in, &url);
    if (own) fclose(in);
    if (st) return fail(st);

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
    if (a.help)    { fl_usage(stdout); return 0; }
    if (a.version) { puts("fatlink " FL_VERSION); return 0; }
    return a.decode ? do_decode(&a) : do_encode(&a);
}
