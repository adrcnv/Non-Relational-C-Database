#ifndef SEGMENT_H
#define SEGMENT_H

#include <stdint.h>
#include <stddef.h>
#include "../utils/utils.h"
#include "../utils/fst.h"

// Segment is a serialized flat buffer (buffer_std*) produced by seg_baker_bake.
// The structs below describe the conceptual layout, not runtime types.
// Navigation is done via offsets and accessor functions over the raw byte buffer.
//
// struct posting_entry {
//     uint32_t   doc_id;
//     uint32_t   position_count;
//     uint32_t   positions[];     // inline array of absolute positions
// };
//
// struct skip_entry {
//     uint32_t   doc_id;          // first doc_id at this skip point
//     uint32_t   posting_offset;  // absolute byte offset to that posting
// };
//
// struct term_postings {
//     uint32_t   term_len;
//     char       term[];          // not null-terminated in the buffer
//     uint32_t   posting_count;
//     uint32_t   skip_count;      // = (posting_count-1)/128 if >128, else 0
//     skip_entry skips[];         // skip_count entries
//     posting_entry postings[];
// };
//
// struct segment_field {
//     uint32_t   field_path_len;
//     char       field_path[];    // not null-terminated in the buffer
//     uint32_t   term_count;
//     uint32_t   term_dict_offset;
//     uint32_t   term_dict_root_addr;
//     uint32_t   term_offsets[];  // one per term, absolute offsets into buffer
//     term_postings terms[];
//     [FST bytes for term dict]
// };
//
// struct segment {
//     uint8_t    padding[4];
//     uint32_t   doc_count;
//     uint32_t   field_count;
//     uint32_t   field_dict_offset;
//     uint32_t   field_dict_root_addr;
//     uint32_t   field_offsets[];  // one per field, absolute offsets into buffer
//     segment_field fields[];
//     [FST bytes for field dict]
// };

// ============================================================================
// Mapped segment (mmap'd from disk)
// ============================================================================

typedef struct mapped_segment mapped_segment;
struct mapped_segment {
    const uint8_t* data;
    size_t         size;
    char*          path;    // file path on disk (owned, malloc'd)
};

// ============================================================================
// Segment format constants
// ============================================================================

#define SKIP_INTERVAL 128

// ============================================================================
// Segment header
// ============================================================================

#define SEG_HEADER_SIZE                 20
#define SEG_HEADER_DOC_COUNT            4
#define SEG_HEADER_FIELD_COUNT          8
#define SEG_HEADER_FIELD_DICT_OFFSET    12
#define SEG_HEADER_FIELD_DICT_ROOT_ADDR 16
#define SEG_HEADER_FIELD_OFFSETS        20

uint32_t segment_doc_count(const uint8_t* data);
uint32_t segment_field_count(const uint8_t* data);

// ============================================================================
// Field lookup
// ============================================================================

// Returns absolute byte offset to field data, or 0 if not found
size_t segment_find_field(const uint8_t* data, const char* field_path);
size_t segment_field_offset_by_ordinal(const uint8_t* data, uint32_t ordinal);

// ============================================================================
// Field accessors (given field_offset from above)
// ============================================================================

// Returns pointer into buffer (NOT null-terminated), writes length to out_len
const char* segment_field_path(const uint8_t* data, size_t field_offset, uint32_t* out_len);
uint32_t segment_field_term_count(const uint8_t* data, size_t field_offset);

// ============================================================================
// Term lookup within a field
// ============================================================================

// Returns absolute byte offset to term data, or 0 if not found
size_t segment_field_find_term(const uint8_t* data, size_t field_offset, const char* term);
size_t segment_field_term_offset_by_ordinal(const uint8_t* data, size_t field_offset, uint32_t ordinal);

// ============================================================================
// Term accessors (given term_offset from above)
// ============================================================================

// Returns pointer into buffer (NOT null-terminated), writes length to out_len
const char* segment_term_text(const uint8_t* data, size_t term_offset, uint32_t* out_len);
uint32_t segment_term_posting_count(const uint8_t* data, size_t term_offset);
uint32_t segment_term_skip_count(const uint8_t* data, size_t term_offset);

// ============================================================================
// Skip data
// ============================================================================

// Binary search skip table for target_doc_id. Returns posting offset to resume
// scanning from, or 0 if no skip entry helps (scan from first posting).
// out_skip_idx is set to the index of the skip entry used (for postings_remaining math); unchanged if returns 0.
size_t segment_term_skip_to(const uint8_t* data, size_t term_offset, uint32_t target_doc_id, uint32_t* out_skip_idx);

// ============================================================================
// Posting iteration
// ============================================================================

// Returns offset to first posting entry after the term header + skip table
size_t segment_term_first_posting(const uint8_t* data, size_t term_offset);

// Posting accessors (given posting_offset)
uint32_t segment_posting_doc_id(const uint8_t* data, size_t posting_offset);
uint32_t segment_posting_position_count(const uint8_t* data, size_t posting_offset);
uint32_t segment_posting_position_at(const uint8_t* data, size_t posting_offset, uint32_t index);

// Advance to the next posting entry (skips over positions)
size_t segment_posting_next(const uint8_t* data, size_t posting_offset);

#endif
