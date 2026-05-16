#ifndef WHITESPACE_TOKENIZER_H
#define WHITESPACE_TOKENIZER_H

#include "tokenizer.h"

#define WHITESPACE_SEPARATORS " \t\n\r"

// Tokenize a single field_value on whitespace, returns vec_arena of token*
vec_arena* whitespace_tokenize(field_value* fv, allocator* alloc);

#endif