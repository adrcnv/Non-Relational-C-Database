#ifndef TOKENIZER_H
#define TOKENIZER_H
#include <stdint.h>
#include <string.h>
#include "../../utils/utils.h"
#include "../../memory alloc/allocator.h"

typedef struct field_value field_value;


typedef struct token token;
struct token {
    str text;           // arena-allocated, null-terminated (see str invariant in utils.h)
    uint32_t pos_delta; // position increment (1 for normal, 0 for synonyms)
    uint32_t start;     // byte offset in original string
};

typedef struct token_stream token_stream;
struct token_stream {
    str field_path;     // dot-notation path, arena-allocated
    uint32_t doc_id;
    vec_arena* tokens;  // vec_arena of token*
};
// Tokenize a single field_value into a vec_arena of token*
vec_arena* tokenize_w_separator(field_value* fv, const char* separator, allocator* alloc);

#endif