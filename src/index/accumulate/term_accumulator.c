#include "term_accumulator.h"
#include <stdlib.h>
#include <string.h>

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Construction
///////////////////////////////////////////////////////////////////////////////////////////////////////////

term_acc* term_acc_create(uint32_t field_map_size, allocator* alloc) {
    term_acc* acc = ALLOC(alloc, sizeof(term_acc));
    if (!acc) return NULL;

    acc->field_map = hash_m_arena_create(field_map_size, alloc);
    if (!acc->field_map) return NULL;

    acc->field_names = vec_arena_create(16, alloc);
    if (!acc->field_names) return NULL;

    acc->field_count = 0;
    acc->doc_count = 0;
    acc->alloc = alloc;

    return acc;
}

field_accumulator* field_accumulator_create(allocator* alloc, token_stream* stream){
    field_accumulator* facc = ALLOC(alloc, sizeof(field_accumulator));
    if (!facc) return NULL;

    facc->field_path = stream->field_path;  // str value copy — aliases stream's bytes
    facc->entries = vec_arena_create(64, alloc);
    if (!facc->entries) return NULL;

    facc->total_tokens = 0;

    return facc;
}

term_entry* term_entry_create(allocator* alloc, token* tok, uint32_t doc_id, uint32_t abs_position){
    term_entry* te = ALLOC(alloc, sizeof(term_entry));
    if (!te) return NULL;

    te->term = tok->text;  // str value copy — aliases token's bytes
    te->doc_id = doc_id;
    te->position = abs_position;

    return te;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Accumulation
///////////////////////////////////////////////////////////////////////////////////////////////////////////

int term_acc_add_token_stream(term_acc* acc, token_stream* stream) {
    if (!acc || !stream) return 0;

    field_accumulator* facc = hash_m_arena_get(acc->field_map, stream->field_path.string);
    if (facc == NULL) {
        facc = field_accumulator_create(acc->alloc, stream);

        hash_m_arena_insert(acc->field_map, stream->field_path.string, facc);
        vec_arena_append(acc->field_names, (void*)stream->field_path.string);
        acc->field_count++;
    }

    uint32_t abs_position = 0;
    for (int32_t i = 0; i < stream->tokens->size; i++) {
        token* tok = vec_arena_get(stream->tokens, i);
        abs_position += tok->pos_delta;

        term_entry* te = term_entry_create(acc->alloc, tok, stream->doc_id, abs_position);

        vec_arena_append(facc->entries, te);
        facc->total_tokens++;
    }

    return 1;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// Accessors
///////////////////////////////////////////////////////////////////////////////////////////////////////////

uint32_t term_acc_field_count(term_acc* acc) {
    return acc->field_count;
}

uint32_t term_acc_doc_count(term_acc* acc) {
    return acc->doc_count;
}
