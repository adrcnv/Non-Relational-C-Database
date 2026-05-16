#ifndef LOWERCASE_FILTER_H
#define LOWERCASE_FILTER_H

#include "filter.h"
#include "../tokenize/tokenizer.h"

// Applies Unicode casefolding (via utf8proc) to each token's text in-place.
// Allocates new arena strings for tokens whose text changes.
vec_arena* lowercase_filter(vec_arena* tokens, allocator* alloc);

#endif
