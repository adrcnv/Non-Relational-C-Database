#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../include/unity/src/unity.h"
#include "../../../src/index/accumulate/term_accumulator.h"
#include "../../../src/memory alloc/allocator.h"
#include "../../../src/memory alloc/memory_alloc.h"

void setUp(void) {}
void tearDown(void) {}

// ============================================================================
// Helpers
// ============================================================================

static char* arena_str(allocator* alloc, const char* s) {
    size_t len = strlen(s);
    char* out = ALLOC(alloc, len + 1);
    memcpy(out, s, len + 1);
    return out;
}

static token* make_token(allocator* alloc, const char* text, uint32_t pos_delta, uint32_t start) {
    token* t = ALLOC(alloc, sizeof(token));
    t->text.string = arena_str(alloc, text);
    t->text.len    = (uint32_t)strlen(text);
    t->pos_delta = pos_delta;
    t->start = start;
    return t;
}

static token_stream* make_stream(allocator* alloc, const char* field_path, uint32_t doc_id,
                                  token** toks, int32_t tok_count) {
    token_stream* ts = ALLOC(alloc, sizeof(token_stream));
    ts->field_path.string = arena_str(alloc, field_path);
    ts->field_path.len    = (uint32_t)strlen(field_path);
    ts->doc_id = doc_id;
    ts->tokens = vec_arena_create(tok_count, alloc);
    for (int32_t i = 0; i < tok_count; i++) {
        vec_arena_append(ts->tokens, toks[i]);
    }
    return ts;
}

// ============================================================================
// Tests
// ============================================================================

void test_term_acc_create() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    term_acc* acc = term_acc_create(16, alloc);
    TEST_ASSERT_NOT_NULL(acc);
    TEST_ASSERT_EQUAL_UINT32(0, term_acc_field_count(acc));
    TEST_ASSERT_EQUAL_UINT32(0, term_acc_doc_count(acc));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_single_doc_accumulation() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    term_acc* acc = term_acc_create(16, alloc);

    token* toks[] = {
        make_token(alloc, "hello", 1, 0),
        make_token(alloc, "world", 1, 6),
    };
    token_stream* ts = make_stream(alloc, "title", 1, toks, 2);
    term_acc_add_token_stream(acc, ts);
    acc->doc_count = 1;

    TEST_ASSERT_EQUAL_UINT32(1, term_acc_field_count(acc));
    TEST_ASSERT_EQUAL_UINT32(1, term_acc_doc_count(acc));

    field_accumulator* facc = hash_m_arena_get(acc->field_map, "title");
    TEST_ASSERT_NOT_NULL(facc);
    TEST_ASSERT_EQUAL_UINT32(2, facc->total_tokens);
    TEST_ASSERT_EQUAL_INT(2, facc->entries->size);

    term_entry* te0 = vec_arena_get(facc->entries, 0);
    term_entry* te1 = vec_arena_get(facc->entries, 1);
    TEST_ASSERT_EQUAL_STRING("hello", te0->term.string);
    TEST_ASSERT_EQUAL_UINT32(5, te0->term.len);
    TEST_ASSERT_EQUAL_UINT32(1, te0->doc_id);
    TEST_ASSERT_EQUAL_UINT32(1, te0->position);

    TEST_ASSERT_EQUAL_STRING("world", te1->term.string);
    TEST_ASSERT_EQUAL_UINT32(5, te1->term.len);
    TEST_ASSERT_EQUAL_UINT32(1, te1->doc_id);
    TEST_ASSERT_EQUAL_UINT32(2, te1->position);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_multiple_fields_accumulation() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    term_acc* acc = term_acc_create(16, alloc);

    token* title_toks[] = { make_token(alloc, "hello", 1, 0) };
    token* body_toks[] = { make_token(alloc, "world", 1, 0) };
    term_acc_add_token_stream(acc, make_stream(alloc, "title", 1, title_toks, 1));
    term_acc_add_token_stream(acc, make_stream(alloc, "body", 1, body_toks, 1));
    acc->doc_count = 1;

    TEST_ASSERT_EQUAL_UINT32(2, term_acc_field_count(acc));

    field_accumulator* f_title = hash_m_arena_get(acc->field_map, "title");
    field_accumulator* f_body = hash_m_arena_get(acc->field_map, "body");
    TEST_ASSERT_NOT_NULL(f_title);
    TEST_ASSERT_NOT_NULL(f_body);

    TEST_ASSERT_EQUAL_UINT32(1, f_title->total_tokens);
    TEST_ASSERT_EQUAL_UINT32(1, f_body->total_tokens);

    term_entry* te_title = vec_arena_get(f_title->entries, 0);
    term_entry* te_body = vec_arena_get(f_body->entries, 0);
    TEST_ASSERT_EQUAL_STRING("hello", te_title->term.string);
    TEST_ASSERT_EQUAL_STRING("world", te_body->term.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_multiple_docs_same_field_accumulation() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    term_acc* acc = term_acc_create(16, alloc);

    token* d1_toks[] = {
        make_token(alloc, "hello", 1, 0),
        make_token(alloc, "world", 1, 6),
    };
    term_acc_add_token_stream(acc, make_stream(alloc, "title", 1, d1_toks, 2));

    token* d2_toks[] = {
        make_token(alloc, "hello", 1, 0),
        make_token(alloc, "earth", 1, 6),
    };
    term_acc_add_token_stream(acc, make_stream(alloc, "title", 2, d2_toks, 2));
    acc->doc_count = 2;

    TEST_ASSERT_EQUAL_UINT32(1, term_acc_field_count(acc));

    field_accumulator* facc = hash_m_arena_get(acc->field_map, "title");
    TEST_ASSERT_EQUAL_UINT32(4, facc->total_tokens);
    TEST_ASSERT_EQUAL_INT(4, facc->entries->size);

    term_entry* te0 = vec_arena_get(facc->entries, 0);
    term_entry* te1 = vec_arena_get(facc->entries, 1);
    term_entry* te2 = vec_arena_get(facc->entries, 2);
    term_entry* te3 = vec_arena_get(facc->entries, 3);

    TEST_ASSERT_EQUAL_UINT32(1, te0->doc_id);
    TEST_ASSERT_EQUAL_UINT32(1, te1->doc_id);
    TEST_ASSERT_EQUAL_UINT32(2, te2->doc_id);
    TEST_ASSERT_EQUAL_UINT32(2, te3->doc_id);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_position_delta_to_absolute() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    term_acc* acc = term_acc_create(16, alloc);

    token* toks[] = {
        make_token(alloc, "quick", 1, 0),
        make_token(alloc, "fast", 0, 0),   // synonym, pos_delta=0
        make_token(alloc, "fox", 1, 6),
    };
    term_acc_add_token_stream(acc, make_stream(alloc, "body", 1, toks, 3));
    acc->doc_count = 1;

    field_accumulator* facc = hash_m_arena_get(acc->field_map, "body");
    term_entry* te0 = vec_arena_get(facc->entries, 0);
    term_entry* te1 = vec_arena_get(facc->entries, 1);
    term_entry* te2 = vec_arena_get(facc->entries, 2);

    TEST_ASSERT_EQUAL_UINT32(1, te0->position);  // quick: pos 1
    TEST_ASSERT_EQUAL_UINT32(1, te1->position);  // fast: same pos (synonym)
    TEST_ASSERT_EQUAL_UINT32(2, te2->position);  // fox: pos 2

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_field_path_length_propagated() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    term_acc* acc = term_acc_create(16, alloc);

    token* toks[] = { make_token(alloc, "value", 1, 0) };
    term_acc_add_token_stream(acc, make_stream(alloc, "user.name", 1, toks, 1));
    acc->doc_count = 1;

    field_accumulator* facc = hash_m_arena_get(acc->field_map, "user.name");
    TEST_ASSERT_NOT_NULL(facc);
    TEST_ASSERT_EQUAL_UINT32(9, facc->field_path.len);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_term_acc_create);
    RUN_TEST(test_single_doc_accumulation);
    RUN_TEST(test_multiple_fields_accumulation);
    RUN_TEST(test_multiple_docs_same_field_accumulation);
    RUN_TEST(test_position_delta_to_absolute);
    RUN_TEST(test_field_path_length_propagated);
    return UNITY_END();
}
