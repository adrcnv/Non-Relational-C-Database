#ifndef FILTER_H
#define FILTER_H
#include "../../utils/utils.h"

uint32_t filter_append(vec_arena* tokens, void* token_text);
uint32_t filter_insert(vec_arena* tokens, uint32_t pos, void* token_text);
uint32_t filter_delete(vec_arena* tokens, uint32_t pos);
uint32_t filter_modify(vec_arena* tokens, uint32_t pos, void* token_text);
void* filter_obtain(vec_arena* tokens, uint32_t pos);

#endif
