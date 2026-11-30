#include "fatlink/inflate.h"
#include <stdlib.h>
#include <string.h>

#define SINK_CAP ((size_t)1 << 20)

fl_status fl_sink_open(fl_sink *s, FILE *f)
{
    s->f = f;
    s->len = 0;
    s->err = 0;
    s->buf = malloc(SINK_CAP);
    return s->buf ? FL_OK : FL_ERR_NOMEM;
}

static void sink_flush(fl_sink *s)
{
    if (s->len && fwrite(s->buf, 1, s->len, s->f) != s->len)
        s->err = 1;
    s->len = 0;
}

void fl_sink_put(fl_sink *s, const void *data, size_t n)
{
    const unsigned char *p = data;
    while (n && !s->err) {
        size_t room = SINK_CAP - s->len;
        size_t c = n < room ? n : room;
        memcpy(s->buf + s->len, p, c);
        s->len += c;
        p += c;
        n -= c;
        if (s->len == SINK_CAP) sink_flush(s);
    }
}

fl_status fl_sink_close(fl_sink *s)
{
    if (!s->err) sink_flush(s);
    free(s->buf);
    s->buf = NULL;
    return s->err ? FL_ERR_IO : FL_OK;
}

static const char *pick(fl_rng *r, size_t *len)
{
    const char *w = FL_LEXICON[(fl_rng_next(r) >> 32) % FL_LEXICON_LEN];
    *len = strlen(w);
    return w;
}

/* "/word/word/..." cut to exactly n bytes */
static void fill_path(fl_sink *s, fl_rng *r, uint64_t n)
{
    char tok[64];
    while (n && !s->err) {
        size_t wl;
        const char *w = pick(r, &wl);
        tok[0] = '/';
        memcpy(tok + 1, w, wl);
        size_t tl = wl + 1;
        size_t c = n < tl ? (size_t)n : tl;
        fl_sink_put(s, tok, c);
        n -= c;
    }
}

/* "word=0123456789abcdef&..." cut to exactly n bytes */
static void fill_query(fl_sink *s, fl_rng *r, uint64_t n)
{
    static const char H[] = "0123456789abcdef";
    char tok[96];
    while (n && !s->err) {
        size_t wl;
        const char *w = pick(r, &wl);
        uint64_t a = fl_rng_next(r);
        memcpy(tok, w, wl);
        tok[wl] = '=';
        for (int i = 0; i < 16; i++)
            tok[wl + 1 + (size_t)i] = H[(a >> (60 - 4 * i)) & 15u];
        tok[wl + 17] = '&';
        size_t tl = wl + 18;
        size_t c = n < tl ? (size_t)n : tl;
        fl_sink_put(s, tok, c);
        n -= c;
    }
}

void fl_inflate(fl_sink *s, fl_rng *rng, uint64_t n)
{
    uint64_t q = n / 2;
    uint64_t p = n - q;
    fill_path(s, rng, p);
    if (q) {
        fl_sink_put(s, "?", 1);
        fill_query(s, rng, q - 1);
    }
}
