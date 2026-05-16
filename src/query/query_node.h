#ifndef QUERY_NODE_H
#define QUERY_NODE_H

#include "../utils/utils.h"
#include "../memory alloc/allocator.h"

#define QUERY_TERM    0
#define QUERY_MATCH   1
#define QUERY_PHRASE  2
#define QUERY_BOOL    3

typedef struct query_node query_node;
struct query_node{
    uint32_t query_type;

    // Inline str — `string == NULL` means absent (bool nodes leave all three blank;
    // analyzed_text starts blank on leaves and is filled at compile time by the analyzer).
    // Bytes are arena-allocated and null-terminated per the str invariant in utils.h.
    str field;
    str raw_text;
    str analyzed_text;

    vec_arena* must;
    vec_arena* should;
    vec_arena* must_not;
};

query_node* query_node_create(uint32_t query_type, str field, str raw_text, str analyzed_text, allocator* alloc);
void query_node_append_must(query_node* parent, query_node* child);
void query_node_append_should(query_node* parent, query_node* child);
void query_node_append_must_not(query_node* parent, query_node* child);

#endif
