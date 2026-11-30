#include "fatlink/entropy.h"
#include <stdio.h>
#include <time.h>

const char *const FL_LEXICON[] = {
    "synergy", "mega", "ultra", "extended", "elongated", "stretchy",
    "unnecessary", "verbose", "sprawling", "lengthy", "gigantic", "protracted",
    "expansive", "interminable", "voluminous", "colossal", "enterprise",
    "scalable", "robust", "holistic", "leverage", "paradigm", "bandwidth",
    "pipeline", "framework", "orchestrate", "mission", "critical", "redundant",
    "excessive", "superfluous", "bloated", "padded", "endless", "infinite",
    "towering", "monumental", "cavernous", "epic", "saga", "marathon",
    "odyssey", "stratosphere", "horizon", "glacial", "meandering", "rambling",
    "winding", "circuitous", "roundabout", "oversized", "jumbo", "maximal",
    "prolix", "wordy", "drawn", "outstretched", "faraway", "reaching",
    "boundless", "vast", "immense", "humongous", "tremendous"
};
const size_t FL_LEXICON_LEN = sizeof(FL_LEXICON) / sizeof(FL_LEXICON[0]);

void fl_rng_seed(fl_rng *r, uint64_t seed)
{
    /* splitmix64 scramble so weak seeds (0, 1, 2...) still give good streams */
    uint64_t z = seed + 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z ^= z >> 31;
    r->s = z ? z : 0x1ULL;
}

uint64_t fl_rng_next(fl_rng *r)
{
    /* xorshift64* */
    uint64_t x = r->s;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    r->s = x;
    return x * 0x2545F4914F6CDD1DULL;
}

uint64_t fl_seed_from_system(void)
{
    uint64_t s = 0;
    FILE *f = fopen("/dev/urandom", "rb");
    if (f) {
        if (fread(&s, sizeof s, 1, f) != 1) s = 0;
        fclose(f);
    }
    if (!s)
        s = ((uint64_t)time(NULL) * 0x9E3779B97F4A7C15ULL) ^ (uint64_t)clock();
    return s;
}
