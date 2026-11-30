#include "args.h"
#include "fatlink/fatlink.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void fl_usage(FILE *f)
{
    fprintf(f,
        "fatlink " FL_VERSION " - make URLs absurdly long, losslessly\n"
        "\n"
        "usage:\n"
        "  fatlink [-x MULT] [-o FILE] [-b BASE] [-S SEED] <url>\n"
        "  fatlink -d [-f FILE | <fatlink> | -]     decode (stdin if no argument)\n"
        "  fatlink -s -x MULT <url>                 print resulting size in bytes\n"
        "\n"
        "options:\n"
        "  -x MULT   length multiplier, 1..10000000000 (default 200)\n"
        "            accepts 4000, 4000x, 10k, 5m, 10g\n"
        "  -o FILE   write the fat link to FILE instead of stdout\n"
        "  -f FILE   read the fat link from FILE (decode mode)\n"
        "  -b BASE   base prefix (default " FL_DEFAULT_BASE ")\n"
        "  -S SEED   fix the padding seed (output becomes reproducible)\n"
        "  -s        dry run: print output size only\n"
        "  -d        decode\n"
        "  -h        help\n"
        "  -V        version\n");
}

int fl_args_parse(int argc, char **argv, fl_args *a)
{
    int c;

    memset(a, 0, sizeof *a);
    a->mult = 200;
    a->base = FL_DEFAULT_BASE;
    opterr = 0;

    while ((c = getopt(argc, argv, "x:o:f:b:S:dshV")) != -1) {
        switch (c) {
        case 'x':
            if (fl_parse_mult(optarg, &a->mult) != FL_OK) {
                fprintf(stderr, "fatlink: bad multiplier '%s' (allowed: 1..%llu)\n",
                        optarg, (unsigned long long)FL_MAX_MULT);
                return -1;
            }
            break;
        case 'o': a->out = optarg; break;
        case 'f': a->in_file = optarg; break;
        case 'b': a->base = optarg; break;
        case 'S': {
            char *end;
            a->seed = strtoull(optarg, &end, 0);
            if (!*optarg || *end) {
                fprintf(stderr, "fatlink: bad seed '%s'\n", optarg);
                return -1;
            }
            a->have_seed = 1;
            break;
        }
        case 'd': a->decode = 1; break;
        case 's': a->size_only = 1; break;
        case 'h': a->help = 1; break;
        case 'V': a->version = 1; break;
        default:
            fprintf(stderr, "fatlink: unknown option or missing value: -%c\n", optopt);
            return -1;
        }
    }
    if (optind < argc) a->positional = argv[optind++];
    if (optind < argc) {
        fprintf(stderr, "fatlink: too many arguments\n");
        return -1;
    }
    return 0;
}
