#ifndef QUERY_COMPILE_H
#define QUERY_COMPILE_H

#include "query_node.h"
#include "query_iterator.h"

// Compile a query_node tree into an iterator tree against a specific segment.
// Returns NULL if the query produces no possible matches in this segment.
// All iterators are arena-allocated via alloc.
query_node_iterator* query_compile(query_node* root, uint8_t* segment_data, allocator* alloc);

#endif
