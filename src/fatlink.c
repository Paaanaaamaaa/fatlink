#include "fatlink/fatlink.h"
#include "fatlink/checksum.h"
#include "fatlink/codec.h"
#include "fatlink/entropy.h"
#include "fatlink/inflate.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define MARK     "/~F1."
#define MARK_LEN 5
#define CRC_LEN  8

const char *fl_strerror(fl_status s)
{
    switch (s) {
    case FL_OK:          return "ok";
    case FL_ERR_ARG:     return "invalid argument";
    case FL_ERR_NOMEM:   return "out of memory";
    case FL_ERR_IO:      return "I/O error";
    case FL_ERR_TOOBIG:  return "value too large";
    case FL_ERR_NOTLINK: return "not a fatlink (marker not found)";
    case FL_ERR_VERSION: return "unsupported fatlink version";
    case FL_ERR_FORMAT:  return "malformed or truncated fatlink";
    case FL_ERR_CRC:     return "checksum mismatch: the link was altered or corrupted";
    }
    return "unknown error";
}

fl_status fl_parse_mult(const char *s, uint64_t *out)
{
    uint64_t v = 0, m = 1;
    size_t i = 0;
    int digits = 0;

    if (!s || !*s) return FL_ERR_ARG;
    for (; s[i] >= '0' && s[i] <= '9'; i++) {
        v = v * 10 + (uint64_t)(s[i] - '0');
        digits++;
        if (v > FL_MAX_MULT) return FL_ERR_TOOBIG;
    }
    if (!digits) return FL_ERR_ARG;
    switch (tolower((unsigned char)s[i])) {
    case 'k': m = 1000ULL;       i++; break;
    case 'm': m = 1000000ULL;    i++; break;
    case 'g': m = 1000000000ULL; i++; break;
    default: break;
    }
    if (v > FL_MAX_MULT / m) return FL_ERR_TOOBIG;
    v *= m;
    if (s[i] == 'x' || s[i] == 'X') i++;
    if (s[i] || v < 1) return FL_ERR_ARG;
    *out = v;
    return FL_OK;
}

static fl_status plan(const char *url, const fl_opts *o, size_t *n, size_t *baselen,
                      uint64_t *header, uint64_t *total)
{
    size_t bl;
    uint64_t want;

    if (!url || !o || !o->base) return FL_ERR_ARG;
    *n = strlen(url);
    if (*n == 0) return FL_ERR_ARG;
    if (*n > FL_MAX_URL) return FL_ERR_TOOBIG;
    if (o->mult < 1 || o->mult > FL_MAX_MULT) return FL_ERR_ARG;
    if (strchr(o->base, '~')) return FL_ERR_ARG;
    bl = strlen(o->base);
    while (bl && o->base[bl - 1] == '/') bl--;
    if (!bl) return FL_ERR_ARG;

    *baselen = bl;
    *header = (uint64_t)bl + MARK_LEN + fl_b64_len(*n) + 1 + CRC_LEN + 1;
    want = (uint64_t)*n * o->mult;
    *total = want > *header ? want : *header;
    return FL_OK;
}

fl_status fl_encode_size(const char *url, const fl_opts *o, uint64_t *total)
{
    size_t n, bl;
