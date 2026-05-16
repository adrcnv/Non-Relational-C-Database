#ifndef SEG_WRITER_H
#define SEG_WRITER_H

#include <stdint.h>
#include "../utils/utils.h"
#include "../memory alloc/allocator.h"
#include "../memory alloc/memory_alloc.h"
#include "../segment/segment.h"

typedef struct term_acc term_acc;

typedef struct seg_writer seg_writer;
struct seg_writer {
    mem_alloc_manager* mem;
    allocator*         alloc;
    term_acc*          acc;
    uint32_t           field_map_size;
};

// Create a new segment writer
seg_writer* seg_writer_create(uint32_t field_map_size);

// Add a raw JSON document to the accumulator
void seg_writer_add_document(seg_writer* writer, char* json);

// Bake accumulated documents into a serialized segment buffer
buffer_std* seg_writer_bake(seg_writer* writer);

// Reset the writer for a new segment cycle (arena reset + fresh term_acc)
void seg_writer_reset(seg_writer* writer);

// Number of documents accumulated so far
uint32_t seg_writer_doc_count(seg_writer* writer);

// Destroy the segment writer and free all resources
void seg_writer_destroy(seg_writer* writer);

#endif