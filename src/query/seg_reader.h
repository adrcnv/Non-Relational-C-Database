#ifndef SEG_READER_H
#define SEG_READER_H

#include <stdint.h>
#include "../utils/utils.h"
#include "../memory alloc/allocator.h"
#include "../memory alloc/memory_alloc.h"

// ---- Query hit: one matching document in one segment ----

typedef struct query_hit query_hit;
struct query_hit {
    uint8_t*    segment_data;   // pointer to segment bytes (not owned)
    uint32_t    doc_id;         // local doc_id within segment
};

// ---- Query result: collected hits across all segments ----

typedef struct query_result query_result;
struct query_result {
    vec_std*    hits;           // vec_std of query_hit* (malloc'd)
    uint32_t    total_hits;
};

void query_result_destroy(query_result* result);

// ---- Segment reader: query execution orchestrator ----

typedef struct seg_reader seg_reader;
struct seg_reader {
    mem_alloc_manager*  mem;
    allocator*          alloc;
};

seg_reader*     seg_reader_create(void);
query_result*   seg_reader_execute(seg_reader* reader, char* query_json,
                                   uint8_t** segments, uint32_t segment_count);
void            seg_reader_destroy(seg_reader* reader);

#endif
