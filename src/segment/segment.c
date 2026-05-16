#include "segment.h"
#include <string.h>

// ============================================================================
// Read helpers
// ============================================================================

static uint32_t read_u32(const uint8_t* data, size_t offset) {
    uint32_t val;
    memcpy(&val, data + offset, sizeof(uint32_t));
    return val;
}

static fst make_fst_view(const uint8_t* data, size_t fst_offset, uint32_t root_addr) {
    fst view;
    view.data = (uint8_t*)(data + fst_offset);
    view.data_len = 0;
    view.root_addr = root_addr - (uint32_t)fst_offset;
    return view;
}

// ============================================================================
// Segment header
// ============================================================================

uint32_t segment_doc_count(const uint8_t* data) {
    return read_u32(data, SEG_HEADER_DOC_COUNT);
}

uint32_t segment_field_count(const uint8_t* data) {
    return read_u32(data, SEG_HEADER_FIELD_COUNT);
}

// ============================================================================
// Field lookup
// ============================================================================

size_t segment_find_field(const uint8_t* data, const char* field_path) {
    uint32_t fst_offset = read_u32(data, SEG_HEADER_FIELD_DICT_OFFSET);
    uint32_t fst_root   = read_u32(data, SEG_HEADER_FIELD_DICT_ROOT_ADDR);

    fst view = make_fst_view(data, fst_offset, fst_root);
    uint32_t ordinal;
    if (!fst_lookup(&view, field_path, &ordinal)) return 0;

    return segment_field_offset_by_ordinal(data, ordinal);
}

size_t segment_field_offset_by_ordinal(const uint8_t* data, uint32_t ordinal) {
    uint32_t field_count = segment_field_count(data);
    if (ordinal >= field_count) return 0;
    return (size_t)read_u32(data, SEG_HEADER_FIELD_OFFSETS + ordinal * 4);
}

// ============================================================================
// Field accessors
// ============================================================================

// Field layout at field_offset:
//   [uint32 field_path_len]
//   [char[] field_path]
//   [uint32 term_count]
//   [uint32 term_dict_offset]
//   [uint32 term_dict_root_addr]
//   [uint32[] term_offsets]

const char* segment_field_path(const uint8_t* data, size_t field_offset, uint32_t* out_len) {
    uint32_t len = read_u32(data, field_offset);
    if (out_len) *out_len = len;
    return (const char*)(data + field_offset + 4);
}

uint32_t segment_field_term_count(const uint8_t* data, size_t field_offset) {
    uint32_t path_len = read_u32(data, field_offset);
    return read_u32(data, field_offset + 4 + path_len);
}

// ============================================================================
// Term lookup within a field
// ============================================================================

static size_t field_term_dict_offset_pos(const uint8_t* data, size_t field_offset) {
    uint32_t path_len = read_u32(data, field_offset);
    return field_offset + 4 + path_len + 4; // skip path_len + path + term_count
}

static size_t field_term_offsets_pos(const uint8_t* data, size_t field_offset) {
    return field_term_dict_offset_pos(data, field_offset) + 8; // skip term_dict_offset + term_dict_root_addr
}

size_t segment_field_find_term(const uint8_t* data, size_t field_offset, const char* term) {
    size_t dict_pos = field_term_dict_offset_pos(data, field_offset);
    uint32_t fst_offset = read_u32(data, dict_pos);
    uint32_t fst_root   = read_u32(data, dict_pos + 4);

    fst view = make_fst_view(data, fst_offset, fst_root);
    uint32_t ordinal;
    if (!fst_lookup(&view, term, &ordinal)) return 0;

    return segment_field_term_offset_by_ordinal(data, field_offset, ordinal);
}

size_t segment_field_term_offset_by_ordinal(const uint8_t* data, size_t field_offset, uint32_t ordinal) {
    uint32_t term_count = segment_field_term_count(data, field_offset);
    if (ordinal >= term_count) return 0;
    size_t table_pos = field_term_offsets_pos(data, field_offset);
    return (size_t)read_u32(data, table_pos + ordinal * 4);
}

// ============================================================================
// Term accessors
// ============================================================================

// Term layout at term_offset:
//   [uint32 term_len]
//   [char[] term]
//   [uint32 posting_count]
//   [uint32 skip_count]
//   [skip_entry * skip_count]   each: [uint32 doc_id] [uint32 posting_offset]
//   posting entries...

const char* segment_term_text(const uint8_t* data, size_t term_offset, uint32_t* out_len) {
    uint32_t len = read_u32(data, term_offset);
    if (out_len) *out_len = len;
    return (const char*)(data + term_offset + 4);
}

uint32_t segment_term_posting_count(const uint8_t* data, size_t term_offset) {
    uint32_t term_len = read_u32(data, term_offset);
    return read_u32(data, term_offset + 4 + term_len);
}

uint32_t segment_term_skip_count(const uint8_t* data, size_t term_offset) {
    uint32_t term_len = read_u32(data, term_offset);
    return read_u32(data, term_offset + 4 + term_len + 4);
}

// Returns offset to the skip table (array of skip entries)
static size_t term_skip_table_offset(const uint8_t* data, size_t term_offset) {
    uint32_t term_len = read_u32(data, term_offset);
    return term_offset + 4 + term_len + 4 + 4; // term_len + term + posting_count + skip_count
}

size_t segment_term_skip_to(const uint8_t* data, size_t term_offset, uint32_t target_doc_id, uint32_t* out_skip_idx) {
    uint32_t sc = segment_term_skip_count(data, term_offset);
    if (sc == 0) return 0;

    size_t table = term_skip_table_offset(data, term_offset);

    // Binary search: find last skip entry with doc_id <= target_doc_id
    uint32_t lo = 0;
    uint32_t hi = sc;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        uint32_t skip_doc = read_u32(data, table + mid * 8);
        if (skip_doc <= target_doc_id) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    if (lo == 0) return 0; // all skip doc_ids are > target, scan from start
    uint32_t best = lo - 1;
    if (out_skip_idx) *out_skip_idx = best;
    return (size_t)read_u32(data, table + best * 8 + 4);
}

size_t segment_term_first_posting(const uint8_t* data, size_t term_offset) {
    uint32_t sc = segment_term_skip_count(data, term_offset);
    size_t table = term_skip_table_offset(data, term_offset);
    return table + sc * 8; // skip past the skip table
}

// ============================================================================
// Posting accessors
// ============================================================================

// Posting layout at posting_offset:
//   [uint32 doc_id]
//   [uint32 position_count]
//   [uint32[] positions]

uint32_t segment_posting_doc_id(const uint8_t* data, size_t posting_offset) {
    return read_u32(data, posting_offset);
}

uint32_t segment_posting_position_count(const uint8_t* data, size_t posting_offset) {
    return read_u32(data, posting_offset + 4);
}

uint32_t segment_posting_position_at(const uint8_t* data, size_t posting_offset, uint32_t index) {
    return read_u32(data, posting_offset + 8 + index * 4);
}

size_t segment_posting_next(const uint8_t* data, size_t posting_offset) {
    uint32_t pos_count = segment_posting_position_count(data, posting_offset);
    return posting_offset + 8 + pos_count * 4;
}
