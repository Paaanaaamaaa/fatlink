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

    if (!s || !*s)
        return FL_ERR_ARG;
    for (; s[i] >= '0' && s[i] <= '9'; i++) {
        v = v * 10 + (uint64_t)(s[i] - '0');
        digits++;
        if (v > FL_MAX_MULT)
            return FL_ERR_TOOBIG;
    }
    if (!digits)
        return FL_ERR_ARG;
    switch (tolower((unsigned char)s[i])) {
    case 'k':
        m = 1000ULL;
        i++;
        break;
    case 'm':
        m = 1000000ULL;
        i++;
        break;
    default:
        break;
    }
    if (v > FL_MAX_MULT / m)
        return FL_ERR_TOOBIG;
    v *= m;
    if (s[i] || v < 1)
        return FL_ERR_ARG;
    *out = v;
    return FL_OK;
}

static fl_status plan(const char *url, const fl_opts *o, size_t *n,
                      size_t *baselen, uint64_t *header, uint64_t *total)
{
    size_t bl;
    uint64_t want;

    if (!url || !o || !o->base)
        return FL_ERR_ARG;
    *n = strlen(url);
    if (*n == 0)
        return FL_ERR_ARG;
    if (*n > FL_MAX_URL)
        return FL_ERR_TOOBIG;
    if (o->mult < 1 || o->mult > FL_MAX_MULT)
        return FL_ERR_ARG;
    if (strchr(o->base, '~'))
        return FL_ERR_ARG;
    bl = strlen(o->base);
    while (bl && o->base[bl - 1] == '/')
        bl--;
    if (!bl)
        return FL_ERR_ARG;

    *baselen = bl;
    *header = (uint64_t)bl + MARK_LEN + fl_b64_len(*n) + 1 + CRC_LEN + 1;
    want = (uint64_t)*n * o->mult;
    *total = want > *header ? want : *header;
    return FL_OK;
}

fl_status fl_encode(const char *url, const fl_opts *o, FILE *out)
{
    size_t n, bl, blen;
    uint64_t header, total;
    char *b64;
    char crc[CRC_LEN];
    fl_sink sink;
    fl_rng rng;
    fl_status st = plan(url, o, &n, &bl, &header, &total);

    if (st)
        return st;
    blen = fl_b64_len(n);
    b64 = malloc(blen + 1);
    if (!b64)
        return FL_ERR_NOMEM;
    fl_b64_encode((const unsigned char *)url, n, b64);
    fl_hex32(fl_crc32(url, n), crc);

    st = fl_sink_open(&sink, out);
    if (st) {
        free(b64);
        return st;
    }
    fl_rng_seed(&rng, o->seed);

    fl_sink_put(&sink, o->base, bl);
    fl_sink_put(&sink, MARK, MARK_LEN);
    fl_sink_put(&sink, b64, blen);
    fl_sink_put(&sink, ".", 1);
    fl_sink_put(&sink, crc, CRC_LEN);
    fl_sink_put(&sink, "~", 1);
    fl_inflate(&sink, &rng, total - header);

    free(b64);
    return fl_sink_close(&sink);
}

fl_status fl_decode(FILE *in, char **url_out)
{
    int c;
    size_t cap = fl_b64_len(FL_MAX_URL) + 1, len = 0, on = 0;
    char *pay;
    char hx[CRC_LEN];
    uint32_t want;
    unsigned char *out;
    fl_status st;

    *url_out = NULL;

    for (;;) {
        while ((c = getc(in)) != EOF && c != '~')
            ;
        if (c == EOF)
            return FL_ERR_NOTLINK;
        c = getc(in);
        if (c != 'F') {
            if (c == EOF)
                return FL_ERR_NOTLINK;
            ungetc(c, in);
            continue;
        }
        c = getc(in);
        if (c == '1')
            break;
        if (c >= '0' && c <= '9')
            return FL_ERR_VERSION;
        if (c == EOF)
            return FL_ERR_NOTLINK;
        ungetc(c, in);
    }
    if (getc(in) != '.')
        return FL_ERR_FORMAT;

    pay = malloc(cap);
    if (!pay)
        return FL_ERR_NOMEM;
    for (;;) {
        c = getc(in);
        if (c == '.')
            break;
        if (c == EOF) {
            free(pay);
            return FL_ERR_FORMAT;
        }
        if (len >= cap) {
            free(pay);
            return FL_ERR_TOOBIG;
        }
        pay[len++] = (char)c;
    }

    for (int i = 0; i < CRC_LEN; i++) {
        c = getc(in);
        if (c == EOF) {
            free(pay);
            return FL_ERR_FORMAT;
        }
        hx[i] = (char)c;
    }
    if (getc(in) != '~' || fl_unhex32(hx, &want) != 0) {
        free(pay);
        return FL_ERR_FORMAT;
    }

    out = malloc(len * 3 / 4 + 1);
    if (!out) {
        free(pay);
        return FL_ERR_NOMEM;
    }
    st = fl_b64_decode(pay, len, out, &on);
    free(pay);
    if (st == FL_OK && (on == 0 || fl_crc32(out, on) != want))
        st = FL_ERR_CRC;
    if (st != FL_OK) {
        free(out);
        return st;
    }

    out[on] = '\0';
    *url_out = (char *)out;
    return FL_OK;
}
