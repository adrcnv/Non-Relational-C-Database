#include "filter.h"

uint32_t filter_append(vec_arena* tokens, void* token_text){
    return vec_arena_append(tokens, token_text);
}

uint32_t filter_insert(vec_arena* tokens, uint32_t pos, void* token_text){
    return vec_arena_insert(tokens, pos, token_text);
}

uint32_t filter_delete(vec_arena* tokens, uint32_t pos){
    return vec_arena_delete(tokens, pos);
}

uint32_t filter_modify(vec_arena* tokens, uint32_t pos, void* token_text){
   return vec_arena_modify(tokens, pos, token_text);
}

void* filter_obtain(vec_arena* tokens, uint32_t pos){
    return vec_arena_get(tokens, pos);
}
