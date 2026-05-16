#include "seg_baker.h"
#include <stdlib.h>
#include <string.h>

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Comparators (static)
///////////////////////////////////////////////////////////////////////////////////////////////////////////

static int cmp_str_ptrs(const void* a, const void* b) {
    const char* sa = *(const char**)a;
    const char* sb = *(const char**)b;
    return strcmp(sa, sb);
}

static int cmp_term_entry(const void* a, const void* b) {
    const term_entry* ea = *(const term_entry**)a;
    const term_entry* eb = *(const term_entry**)b;
    int cmp = strcmp(ea->term.string, eb->term.string);
    if (cmp != 0) return cmp;
    if (ea->doc_id < eb->doc_id) return -1;
    if (ea->doc_id > eb->doc_id) return 1;
    if (ea->position < eb->position) return -1;
    if (ea->position > eb->position) return 1;
    return 0;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Serialization helpers
///////////////////////////////////////////////////////////////////////////////////////////////////////////

static void patch_uint32_in_buffer(buffer_std* buf, size_t offset, uint32_t value) {
    memcpy(buf->data + offset, &value, sizeof(uint32_t));
}

static size_t reserve_offset_table(uint32_t count, buffer_std* buf) {
    size_t table_offset = buf->size;
    uint8_t zeroes[4] = {0};
    for (uint32_t i = 0; i < count; i++) {
        buffer_std_append(buf, zeroes, sizeof(uint32_t));
    }
    return table_offset;
}

static uint32_t count_unique_terms_in_sorted_entries(field_accumulator* facc) {
    if (facc->entries->size == 0) return 0;
    uint32_t count = 1;
    for (int32_t i = 1; i < facc->entries->size; i++) {
        term_entry* prev = vec_arena_get(facc->entries, i - 1);
        term_entry* curr = vec_arena_get(facc->entries, i);
        if (strcmp(prev->term.string, curr->term.string) != 0) count++;
    }
    return count;
}

// Pre-count unique doc_ids (= posting count) per term in sorted entries.
// Returns malloc'd array of term_count uint32_t values. Caller frees.
static uint32_t* count_postings_per_term(field_accumulator* facc, uint32_t term_count) {
    uint32_t* counts = calloc(term_count, sizeof(uint32_t));
    if (!counts) return NULL;

    uint32_t tidx = 0;
    const char* current_term = NULL;
    uint32_t current_doc = UINT32_MAX;

    for (int32_t i = 0; i < facc->entries->size; i++) {
        term_entry* te = vec_arena_get(facc->entries, i);
        if (current_term == NULL || strcmp(current_term, te->term.string) != 0) {
            if (current_term != NULL) tidx++;
            current_term = te->term.string;
            current_doc = UINT32_MAX;
        }
        if (te->doc_id != current_doc) {
            counts[tidx]++;
            current_doc = te->doc_id;
        }
    }
    return counts;
}

static uint32_t skip_count_for_postings(uint32_t posting_count) {
    return (posting_count > SKIP_INTERVAL) ? (posting_count - 1) / SKIP_INTERVAL : 0;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Serialization: segment header
///////////////////////////////////////////////////////////////////////////////////////////////////////////

// Layout (20 bytes):
//   [0]  4 bytes padding
//   [4]  uint32 doc_count
//   [8]  uint32 field_count
//   [12] uint32 field_dict_offset       (patched)
//   [16] uint32 field_dict_root_addr    (patched)

static void write_segment_header(term_acc* acc, buffer_std* buf) {
    uint8_t header[SEG_HEADER_SIZE] = {0};
    memcpy(header + 4, &acc->doc_count,  4);
    memcpy(header + 8, &acc->field_count, 4);
    buffer_std_append(buf, header, SEG_HEADER_SIZE);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Serialization: per-field
///////////////////////////////////////////////////////////////////////////////////////////////////////////

// Field layout:
//   [uint32 field_path_len] [char[] field_path]
//   [uint32 term_count]
//   [uint32 term_dict_offset]       (patched)
//   [uint32 term_dict_root_addr]    (patched)
//   [uint32 * term_count]           term offset table (patched)
//   For each term:
//     [uint32 term_len] [char[] term]
//     [uint32 posting_count]
//     [uint32 skip_count]
//     [skip_entry * skip_count]     each: [uint32 doc_id] [uint32 posting_offset]
//     For each posting:
//       [uint32 doc_id]
//       [uint32 position_count]     (patched)
//       [uint32[] positions]
//   [FST bytes for term dict]

static void write_serialized_field(field_accumulator* facc, buffer_std* buf, allocator* arena) {
    qsort(facc->entries->records, facc->entries->size, sizeof(void*), cmp_term_entry);

    uint32_t term_count = count_unique_terms_in_sorted_entries(facc);
    uint32_t* postings_per_term = count_postings_per_term(facc, term_count);

    // Field header
    buffer_std_append(buf, &facc->field_path.len, sizeof(uint32_t));
    buffer_std_append(buf, facc->field_path.string, facc->field_path.len);
    buffer_std_append(buf, &term_count, sizeof(uint32_t));
    size_t term_dict_offset_pos = buf->size;
    reserve_offset_table(2, buf); // term_dict_offset + term_dict_root_addr

    // Term offset table (one uint32 per term, patched as we write each term)
    size_t term_offset_table_pos = reserve_offset_table(term_count, buf);

    // Walk sorted entries, write postings, build term FST
    fst_builder* tfb = fst_builder_create(arena);
    uint32_t term_idx = 0;

    const char* current_term = NULL;
    uint32_t current_doc_id = UINT32_MAX;
    uint32_t posting_count = 0;
    size_t position_count_pos = 0;
    uint32_t position_count = 0;

    // Skip data state (per-term)
    size_t skip_table_pos = 0;
    uint32_t skip_count = 0;

    for (int32_t i = 0; i < facc->entries->size; i++) {
        term_entry* te = vec_arena_get(facc->entries, i);

        // --- new term boundary ---
        if (current_term == NULL || strcmp(current_term, te->term.string) != 0) {
            // patch previous term's last posting
            if (current_term != NULL) {
                patch_uint32_in_buffer(buf, position_count_pos, position_count);
            }

            // record this term's offset in the table
            patch_uint32_in_buffer(buf, term_offset_table_pos + term_idx * 4, (uint32_t)buf->size);

            fst_builder_insert(tfb, te->term.string, term_idx);

            // write term header: term_len, term, posting_count, skip_count
            buffer_std_append(buf, &te->term.len, sizeof(uint32_t));
            buffer_std_append(buf, te->term.string, te->term.len);
            buffer_std_append(buf, &postings_per_term[term_idx], sizeof(uint32_t));

            skip_count = skip_count_for_postings(postings_per_term[term_idx]);
            buffer_std_append(buf, &skip_count, sizeof(uint32_t));
            // reserve skip table: each entry is (doc_id, posting_offset) = 8 bytes
            skip_table_pos = reserve_offset_table(skip_count * 2, buf);

            current_term = te->term.string;
            current_doc_id = UINT32_MAX;
            posting_count = 0;
            term_idx++;
        }

        // --- new doc boundary ---
        if (te->doc_id != current_doc_id) {
            // patch previous posting's position count
            if (current_doc_id != UINT32_MAX) {
                patch_uint32_in_buffer(buf, position_count_pos, position_count);
            }

            // record skip entry if this posting lands on a skip interval boundary
            // posting_count is 0-indexed here; skip[0] points to posting SKIP_INTERVAL
            if (posting_count > 0 && posting_count % SKIP_INTERVAL == 0) {
                uint32_t skip_idx = (posting_count / SKIP_INTERVAL) - 1;
                patch_uint32_in_buffer(buf, skip_table_pos + skip_idx * 8, te->doc_id);
                patch_uint32_in_buffer(buf, skip_table_pos + skip_idx * 8 + 4, (uint32_t)buf->size);
            }

            // write posting header
            buffer_std_append(buf, &te->doc_id, sizeof(uint32_t));
            position_count_pos = buf->size;
            uint32_t zero = 0;
            buffer_std_append(buf, &zero, sizeof(uint32_t)); // position_count placeholder

            current_doc_id = te->doc_id;
            posting_count++;
            position_count = 0;
        }

        // --- write position ---
        buffer_std_append(buf, &te->position, sizeof(uint32_t));
        position_count++;
    }

    // Patch last term's last posting
    if (current_term != NULL) {
        patch_uint32_in_buffer(buf, position_count_pos, position_count);
    }

    free(postings_per_term);

    // Write term dict FST, patch field header
    size_t fst_start = buf->size;
    uint32_t fst_root = fst_builder_finish_into_buffer(tfb, buf);
    patch_uint32_in_buffer(buf, term_dict_offset_pos, (uint32_t)fst_start);
    patch_uint32_in_buffer(buf, term_dict_offset_pos + 4, fst_root);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Serialization: full segment
///////////////////////////////////////////////////////////////////////////////////////////////////////////

buffer_std* seg_baker_bake(term_acc* acc, allocator* alloc) {
    if (!acc) return NULL;

    buffer_std* buf = buffer_std_create(4096);
    write_segment_header(acc, buf);

    // Sort field names lexicographically
    qsort(acc->field_names->records, acc->field_names->size, sizeof(void*), cmp_str_ptrs);

    // Reserve field offset table (one uint32 per field, patched below)
    size_t field_offset_table_pos = reserve_offset_table(acc->field_count, buf);

    // Build field dict FST + write each field's data
    fst_builder* fb = fst_builder_create(alloc);

    for (int32_t i = 0; i < acc->field_names->size; i++) {
        char* field_path = vec_arena_get(acc->field_names, i);
        fst_builder_insert(fb, field_path, (uint32_t)i);

        // Record this field's offset
        patch_uint32_in_buffer(buf, field_offset_table_pos + i * 4, (uint32_t)buf->size);

        field_accumulator* facc = hash_m_arena_get(acc->field_map, field_path);
        write_serialized_field(facc, buf, alloc);
    }

    // Write field dict FST, patch segment header
    size_t fst_start = buf->size;
    uint32_t fst_root = fst_builder_finish_into_buffer(fb, buf);
    patch_uint32_in_buffer(buf, SEG_HEADER_FIELD_DICT_OFFSET, (uint32_t)fst_start);
    patch_uint32_in_buffer(buf, SEG_HEADER_FIELD_DICT_ROOT_ADDR, fst_root);

    return buf;
}
