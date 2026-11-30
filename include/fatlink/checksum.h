#ifndef FATLINK_CHECKSUM_H
#define FATLINK_CHECKSUM_H

#include <stddef.h>
#include <stdint.h>

uint32_t fl_crc32(const void *data, size_t n);

#endif
