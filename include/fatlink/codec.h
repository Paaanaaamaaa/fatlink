#ifndef FATLINK_CODEC_H
#define FATLINK_CODEC_H

#include <stddef.h>
#include <stdint.h>
#include "fatlink/error.h"

/* unpadded base64url */
size_t fl_b64_len(size_t n);
size_t fl_b64_encode(const unsigned char *in, size_t n, char *out);
fl_status fl_b64_decode(const char *in, size_t n, unsigned char *out, size_t *outn);

/* 32-bit value <-> 8 hex chars (no NUL) */
void fl_hex32(uint32_t v, char out[8]);
int fl_unhex32(const char in[8], uint32_t *v);

#endif
