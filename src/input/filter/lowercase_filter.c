#include "lowercase_filter.h"
#include <utf8proc/utf8proc.h>
#include <stdlib.h>
#include <string.h>

vec_arena* lowercase_filter(vec_arena* tokens, allocator* alloc) {
    if (!tokens) return NULL;

    for (int32_t i = 0; i < tokens->size; i++) {
        token* t = (token*)vec_arena_get(tokens, i);
        if (!t || !t->text.string || t->text.len == 0) continue;

        utf8proc_uint8_t* folded = NULL;
        utf8proc_ssize_t folded_len = utf8proc_map(
            (const utf8proc_uint8_t*)t->text.string,
            (utf8proc_ssize_t)t->text.len,
            &folded,
            UTF8PROC_CASEFOLD | UTF8PROC_STABLE
        );

        if (folded_len < 0 || !folded) continue; // malformed input — leave token as-is

        // If casefolding produced identical bytes, skip allocation
        if ((uint32_t)folded_len == t->text.len && memcmp(t->text.string, folded, t->text.len) == 0) {
            free(folded);
            continue;
        }

        // Copy folded text into arena (with null terminator — str invariant)
        char* arena_text = ALLOC(alloc, (uint32_t)folded_len + 1);
        if (!arena_text) {
            free(folded);
            continue;
        }
        memcpy(arena_text, folded, folded_len);
        arena_text[folded_len] = '\0';
        free(folded);

        t->text.string = arena_text;
        t->text.len    = (uint32_t)folded_len;
    }

    return tokens;
}
