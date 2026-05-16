#ifndef QUERY_ITERATOR_H
#define QUERY_ITERATOR_H

#include "../utils/utils.h"
#include "../memory alloc/allocator.h"

// Iterator types are independent of query_node — they are produced by the
// (not-yet-implemented) compile stage that walks a query_node tree per segment
// and lowers each node into iterators against that segment's bytes. Iterators
// reference segment storage as raw uint8_t* — segment.h is a private detail of
// query_iterator.c, not part of this header's contract.

typedef struct query_node_iterator query_node_iterator;
struct query_node_iterator {
    uint32_t (*advance)(query_node_iterator* self, uint32_t target);  // next doc_id >= target
    uint32_t current_doc_id;
    uint32_t cost;
};

typedef struct term_iterator term_iterator;
struct term_iterator{
    query_node_iterator base;    // must be first due to padding and pointer math

    uint8_t* segment_data_ptr;
    size_t posting_offset;
    size_t current_posting_offset;  // posting offset of last returned doc (for position access)
    size_t term_offset;
    uint32_t posting_count;
    uint32_t postings_remaining;
};

term_iterator* term_iterator_create(uint8_t* segment_ptr, const char* field, const char* term, allocator* alloc);
uint32_t term_iterator_advance(term_iterator* iterator, uint32_t target);
uint32_t term_iterator_position_count(term_iterator* iterator);
uint32_t term_iterator_position_at(term_iterator* iterator, uint32_t index);


typedef struct and_iterator and_iterator;
struct and_iterator{
    query_node_iterator base; // must be first due to padding and pointer math

    vec_arena* children;
};
and_iterator* and_iterator_create(vec_arena* children, allocator* alloc);
uint32_t and_iterator_advance(and_iterator* iterator, uint32_t target);

typedef struct or_iterator or_iterator;
struct or_iterator{
    query_node_iterator base;

    vec_arena* children;
};
or_iterator* or_iterator_create(vec_arena* children, allocator* alloc);
uint32_t or_iterator_advance(or_iterator* iterator, uint32_t target);

typedef struct not_iterator not_iterator;
struct not_iterator{
    query_node_iterator base;

    vec_arena* children;
};
not_iterator* not_iterator_create(vec_arena* children, allocator* alloc);
uint32_t not_iterator_advance(not_iterator* iterator, uint32_t target);

// phrase_iterator: all terms must appear in doc AND at consecutive positions.
// terms[] is ordered by phrase position (term[0] at pos p, term[1] at p+1, etc.)
// Wraps an and_iterator for existence check, then verifies positions.
typedef struct phrase_iterator phrase_iterator;
struct phrase_iterator {
    query_node_iterator base;    // must be first

    and_iterator*       and_child;
    term_iterator**     terms;   // phrase-order term iterators (arena-allocated array of ptrs)
    uint32_t            term_count;
};

phrase_iterator* phrase_iterator_create(term_iterator** terms, uint32_t term_count, allocator* alloc);
uint32_t phrase_iterator_advance(phrase_iterator* iterator, uint32_t target);

#endif
