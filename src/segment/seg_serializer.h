#ifndef SEG_SERIALIZER_H
#define SEG_SERIALIZER_H

#include <stddef.h>
#include <stdint.h>
#include "../utils/utils.h"

// Write baked segment to disk, mmap it back. Returns mapped pointer, writes size to out_size.
// Caller is responsible for freeing the buffer_std after this returns.
const uint8_t* seg_serializer_flush(buffer_std* segment, const char* path, size_t* out_size);

// Load existing segment from disk via mmap (cold start).
const uint8_t* seg_serializer_load(const char* path, size_t* out_size);

// Unmap a segment. Returns 1 on success, 0 on failure.
int seg_serializer_unmap(const uint8_t* data, size_t size);

#endif
