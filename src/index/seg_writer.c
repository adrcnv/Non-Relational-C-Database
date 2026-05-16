#include "seg_writer.h"
#include "accumulate/term_accumulator.h"
#include "seg_baker.h"
#include "../input/document_parse/document_parse.h"
#include "../input/tokenize/whitespace_tokenizer.h"
#include "../input/filter/standard_filter.h"
#include "../input/filter/lowercase_filter.h"
#include <stdlib.h>

// ============================================================================
// Construction / Destruction
// ============================================================================

seg_writer* seg_writer_create(uint32_t field_map_size) {
    seg_writer* writer = malloc(sizeof(seg_writer));
    if (!writer) return NULL;

    writer->mem = mem_alloc_manager_construct();
    if (!writer->mem) { free(writer); return NULL; }

    writer->alloc = allocator_create_arena(writer->mem);
    if (!writer->alloc) { mem_alloc_manager_destroy(writer->mem); free(writer); return NULL; }

    writer->acc = term_acc_create(field_map_size, writer->alloc);
    if (!writer->acc) { allocator_destroy(writer->alloc); mem_alloc_manager_destroy(writer->mem); free(writer); return NULL; }

    writer->field_map_size = field_map_size;

    return writer;
}

void seg_writer_reset(seg_writer* writer) {
    if (!writer) return;
    mem_alloc_manager_reset(writer->mem);
    writer->acc = term_acc_create(writer->field_map_size, writer->alloc);
}

uint32_t seg_writer_doc_count(seg_writer* writer) {
    if (!writer || !writer->acc) return 0;
    return writer->acc->doc_count;
}

void seg_writer_destroy(seg_writer* writer) {
    if (!writer) return;
    allocator_destroy(writer->alloc);
    mem_alloc_manager_destroy(writer->mem);
    free(writer);
}

// ============================================================================
// Document ingestion
// ============================================================================

static vec_arena* parse_document(seg_writer* writer, char* json) {
    return crawl_through_attributes(json, writer->alloc);
}

static vec_arena* tokenize_field(seg_writer* writer, field_value* fv) {
    return whitespace_tokenize(fv, writer->alloc);
}

static vec_arena* filter_tokens(vec_arena* tokens, allocator* alloc) {
    tokens = standard_filter(tokens);
    tokens = lowercase_filter(tokens, alloc);
    return tokens;
}

static token_stream* build_token_stream(allocator* alloc, vec_arena* tokens, field_value* fv, uint32_t doc_id) {
    token_stream* ts = ALLOC(alloc, sizeof(token_stream));
    if (!ts) return NULL;

    ts->field_path = fv->field_path;  // str value copy — aliases field_value's bytes
    ts->doc_id = doc_id;
    ts->tokens = tokens;

    return ts;
}

static void accumulate_document(seg_writer* writer, vec_arena* field_values) {
    uint32_t doc_id = writer->acc->doc_count;
    for (int32_t i = 0; i < field_values->size; i++) {
        field_value* fv = vec_arena_get(field_values, i);

        vec_arena* tokens = tokenize_field(writer, fv);
        if (!tokens) continue;

        tokens = filter_tokens(tokens, writer->alloc);

        token_stream* stream = build_token_stream(writer->alloc, tokens, fv, doc_id);
        if (!stream) continue;

        term_acc_add_token_stream(writer->acc, stream);
    }
    writer->acc->doc_count++;
}

void seg_writer_add_document(seg_writer* writer, char* json) {
    vec_arena* field_values = parse_document(writer, json);
    if (!field_values) return;

    accumulate_document(writer, field_values);
}

// ============================================================================
// Bake
// ============================================================================

buffer_std* seg_writer_bake(seg_writer* writer) {
    if (!writer || writer->acc->doc_count == 0) return NULL;

    buffer_std* segment = seg_baker_bake(writer->acc, writer->alloc);

    return segment;
}