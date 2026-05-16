#include "whitespace_tokenizer.h"

vec_arena* whitespace_tokenize(field_value* fv, allocator* alloc) {
    return tokenize_w_separator(fv, WHITESPACE_SEPARATORS, alloc);
}
