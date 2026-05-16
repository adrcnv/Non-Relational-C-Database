#include "seg_reader.h"
#include "query_parse.h"
#include "query_compile.h"
#include "query_iterator.h"

#include <stdlib.h>

// ============================================================================
// Construction / Destruction
// ============================================================================

seg_reader* seg_reader_create(void) {
    seg_reader* reader = malloc(sizeof(seg_reader));
    if (!reader) return NULL;

    reader->mem = mem_alloc_manager_construct();
    if (!reader->mem) { free(reader); return NULL; }

    reader->alloc = allocator_create_arena(reader->mem);
    if (!reader->alloc) { mem_alloc_manager_destroy(reader->mem); free(reader); return NULL; }

    return reader;
}

void seg_reader_destroy(seg_reader* reader) {
    if (!reader) return;
    allocator_destroy(reader->alloc);
    mem_alloc_manager_destroy(reader->mem);
    free(reader);
}

void query_result_destroy(query_result* result) {
    if (!result) return;
    vec_std_free_deep(result->hits, free);
    free(result);
}

// ============================================================================
// Query execution
// ============================================================================

query_result* seg_reader_execute(seg_reader* reader, char* query_json,
                                 uint8_t** segments, uint32_t segment_count) {
    // Parse query (arena-allocated tree)
    query_node* root = parse_query(query_json, reader->alloc);
    if (!root) {
        mem_alloc_manager_reset(reader->mem);
        return NULL;
    }

    // Allocate result in std world — must outlive arena reset
    query_result* result = malloc(sizeof(query_result));
    if (!result) {
        mem_alloc_manager_reset(reader->mem);
        return NULL;
    }
    result->hits = vec_std_create(16);
    result->total_hits = 0;

    // Compile and drain against each segment
    for (uint32_t i = 0; i < segment_count; i++) {
        query_node_iterator* it = query_compile(root, segments[i], reader->alloc);
        if (!it) continue;

        uint32_t doc_id = it->advance(it, 0);
        while (doc_id != UINT32_MAX) {
            query_hit* hit = malloc(sizeof(query_hit));
            if (hit) {
                hit->segment_data = segments[i];
                hit->doc_id = doc_id;
                vec_std_append(result->hits, hit);
                result->total_hits++;
            }
            doc_id = it->advance(it, doc_id + 1);
        }
    }

    // Arena held query tree + iterators + analysis tokens — all transient
    mem_alloc_manager_reset(reader->mem);

    return result;
}
