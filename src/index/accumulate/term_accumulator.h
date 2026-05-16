#ifndef TERM_ACCUMULATOR_H
#define TERM_ACCUMULATOR_H

#include <stdint.h>
#include "../../utils/utils.h"
#include "../../memory alloc/allocator.h"
#include "../../input/tokenize/tokenizer.h"

// One occurrence of a term in a document at a position
typedef struct term_entry term_entry;
struct term_entry {
    str      term;       // arena-allocated (aliased from token->text)
    uint32_t doc_id;
    uint32_t position;   // absolute position (computed from pos_delta)
};

// Per-field accumulation structure
typedef struct field_accumulator field_accumulator;
struct field_accumulator {
    str        field_path;         // arena-allocated (aliased from token_stream->field_path)
    vec_arena* entries;            // vec_arena of term_entry* (unsorted)
    uint32_t   total_tokens;
};

// Top-level term accumulator
typedef struct term_acc term_acc;
struct term_acc {
    hash_m_arena* field_map;         // field_path -> field_accumulator*
    vec_arena*    field_names;       // for iteration (hash_m has no iterator)
    uint32_t      field_count;
    uint32_t      doc_count;
    allocator*    alloc;
};

// Construction
term_acc* term_acc_create(uint32_t field_map_size, allocator* alloc);
field_accumulator* field_accumulator_create(allocator* alloc, token_stream* stream);
term_entry* term_entry_create(allocator* alloc, token* tok, uint32_t doc_id, uint32_t abs_position);

// Accumulation
int term_acc_add_token_stream(term_acc* acc, token_stream* stream);

// Accessors
uint32_t term_acc_field_count(term_acc* acc);
uint32_t term_acc_doc_count(term_acc* acc);

#endif
