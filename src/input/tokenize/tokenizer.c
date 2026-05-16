#include "tokenizer.h"
#include "../document_parse/document_parse.h"
#include <stdlib.h>

vec_arena* tokenize_w_separator(field_value* fv, const char* separator, allocator* alloc) {
    if (!fv || !separator) return NULL;

    vec_arena* tokens = vec_arena_create(16, alloc);
    if (!tokens) return NULL;

    const char* base = fv->raw_text.string;
    const char* s = fv->raw_text.string;

    while (*s != '\0') {
        size_t skip = strspn(s, separator);
        s += skip;
        if (*s == '\0') break;

        size_t len = strcspn(s, separator);

        token* tok = ALLOC(alloc, sizeof(token));
        if (!tok) return NULL;

        char* buf = ALLOC(alloc, len + 1);
        if (!buf) return NULL;
        memcpy(buf, s, len);
        buf[len] = '\0';

        tok->text.string = buf;
        tok->text.len    = (uint32_t)len;
        tok->pos_delta   = 1;
        tok->start       = (uint32_t)(s - base);

        vec_arena_append(tokens, tok);
        s += len;
    }

    return tokens;
}