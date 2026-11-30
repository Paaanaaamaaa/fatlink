#ifndef FATLINK_ENTROPY_H
#define FATLINK_ENTROPY_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s;
} fl_rng;

void fl_rng_seed(fl_rng *r, uint64_t seed);
uint64_t fl_rng_next(fl_rng *r);
uint64_t fl_seed_from_system(void);

extern const char *const FL_LEXICON[];
extern const size_t FL_LEXICON_LEN;

#endif
