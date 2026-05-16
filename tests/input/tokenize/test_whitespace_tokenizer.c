#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../include/unity/src/unity.h"
#include "../../../src/input/tokenize/whitespace_tokenizer.h"
#include "../../../src/input/document_parse/document_parse.h"
#include "../../../src/memory alloc/allocator.h"
#include "../../../src/memory alloc/memory_alloc.h"

void setUp(void) {}
void tearDown(void) {}

// ============================================================================
// whitespace_tokenize tests
// ============================================================================

void test_single_field_single_token() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"hello\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    TEST_ASSERT_NOT_NULL(tokens);
    TEST_ASSERT_EQUAL_INT(1, tokens->size);

    token* tok = vec_arena_get(tokens, 0);
    TEST_ASSERT_EQUAL_STRING("hello", tok->text.string);
    TEST_ASSERT_EQUAL_UINT32(5, tok->text.len);
    TEST_ASSERT_EQUAL_UINT32(1, tok->pos_delta);
    TEST_ASSERT_EQUAL_UINT32(0, tok->start);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_single_field_multiple_tokens() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"hello world foo\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    TEST_ASSERT_NOT_NULL(tokens);
    TEST_ASSERT_EQUAL_INT(3, tokens->size);

    token* t0 = vec_arena_get(tokens, 0);
    token* t1 = vec_arena_get(tokens, 1);
    token* t2 = vec_arena_get(tokens, 2);

    TEST_ASSERT_EQUAL_STRING("hello", t0->text.string);
    TEST_ASSERT_EQUAL_UINT32(0, t0->start);

    TEST_ASSERT_EQUAL_STRING("world", t1->text.string);
    TEST_ASSERT_EQUAL_UINT32(6, t1->start);

    TEST_ASSERT_EQUAL_STRING("foo", t2->text.string);
    TEST_ASSERT_EQUAL_UINT32(12, t2->start);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_multiple_fields() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"hello world\", \"body\": \"quick brown fox\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_EQUAL_INT(2, fields->size);

    field_value* fv0 = vec_arena_get(fields, 0);
    vec_arena* tokens0 = whitespace_tokenize(fv0, alloc);
    TEST_ASSERT_EQUAL_STRING("title", fv0->field_path.string);
    TEST_ASSERT_EQUAL_INT(2, tokens0->size);

    field_value* fv1 = vec_arena_get(fields, 1);
    vec_arena* tokens1 = whitespace_tokenize(fv1, alloc);
    TEST_ASSERT_EQUAL_STRING("body", fv1->field_path.string);
    TEST_ASSERT_EQUAL_INT(3, tokens1->size);

    token* b0 = vec_arena_get(tokens1, 0);
    token* b1 = vec_arena_get(tokens1, 1);
    token* b2 = vec_arena_get(tokens1, 2);
    TEST_ASSERT_EQUAL_STRING("quick", b0->text.string);
    TEST_ASSERT_EQUAL_STRING("brown", b1->text.string);
    TEST_ASSERT_EQUAL_STRING("fox", b2->text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_leading_trailing_whitespace() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"  hello  world  \"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    TEST_ASSERT_EQUAL_INT(2, tokens->size);

    token* t0 = vec_arena_get(tokens, 0);
    token* t1 = vec_arena_get(tokens, 1);
    TEST_ASSERT_EQUAL_STRING("hello", t0->text.string);
    TEST_ASSERT_EQUAL_UINT32(2, t0->start);
    TEST_ASSERT_EQUAL_STRING("world", t1->text.string);
    TEST_ASSERT_EQUAL_UINT32(9, t1->start);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_tabs_and_newlines() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"hello\\tworld\\nfoo\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    TEST_ASSERT_EQUAL_INT(3, tokens->size);

    token* t0 = vec_arena_get(tokens, 0);
    token* t1 = vec_arena_get(tokens, 1);
    token* t2 = vec_arena_get(tokens, 2);
    TEST_ASSERT_EQUAL_STRING("hello", t0->text.string);
    TEST_ASSERT_EQUAL_STRING("world", t1->text.string);
    TEST_ASSERT_EQUAL_STRING("foo", t2->text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_empty_field() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    TEST_ASSERT_NOT_NULL(tokens);
    TEST_ASSERT_EQUAL_INT(0, tokens->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_whitespace_only_field() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"   \"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    TEST_ASSERT_EQUAL_INT(0, tokens->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_nested_field_tokenized() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"user\": {\"bio\": \"likes fast code\"}}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_EQUAL_INT(1, fields->size);
    field_value* fv = vec_arena_get(fields, 0);
    TEST_ASSERT_EQUAL_STRING("user.bio", fv->field_path.string);

    vec_arena* tokens = whitespace_tokenize(fv, alloc);
    TEST_ASSERT_EQUAL_INT(3, tokens->size);

    token* t0 = vec_arena_get(tokens, 0);
    token* t1 = vec_arena_get(tokens, 1);
    token* t2 = vec_arena_get(tokens, 2);
    TEST_ASSERT_EQUAL_STRING("likes", t0->text.string);
    TEST_ASSERT_EQUAL_STRING("fast", t1->text.string);
    TEST_ASSERT_EQUAL_STRING("code", t2->text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_number_field_tokenized() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"price\": 42.5}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    TEST_ASSERT_EQUAL_STRING("price", fv->field_path.string);

    vec_arena* tokens = whitespace_tokenize(fv, alloc);
    TEST_ASSERT_EQUAL_INT(1, tokens->size);

    token* tok = vec_arena_get(tokens, 0);
    TEST_ASSERT_EQUAL_STRING("42.500000", tok->text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_pos_delta_sequential() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"one two three\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    for (int32_t i = 0; i < tokens->size; i++) {
        token* tok = vec_arena_get(tokens, i);
        TEST_ASSERT_EQUAL_UINT32(1, tok->pos_delta);
    }

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_null_inputs() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* result = whitespace_tokenize(NULL, alloc);
    TEST_ASSERT_NULL(result);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_single_field_single_token);
    RUN_TEST(test_single_field_multiple_tokens);
    RUN_TEST(test_multiple_fields);
    RUN_TEST(test_leading_trailing_whitespace);
    RUN_TEST(test_tabs_and_newlines);
    RUN_TEST(test_empty_field);
    RUN_TEST(test_whitespace_only_field);
    RUN_TEST(test_nested_field_tokenized);
    RUN_TEST(test_number_field_tokenized);
    RUN_TEST(test_pos_delta_sequential);
    RUN_TEST(test_null_inputs);
    return UNITY_END();
}
