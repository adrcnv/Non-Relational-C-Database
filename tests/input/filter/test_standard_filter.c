#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../include/unity/src/unity.h"
#include "../../../src/input/filter/standard_filter.h"
#include "../../../src/input/tokenize/whitespace_tokenizer.h"
#include "../../../src/input/document_parse/document_parse.h"
#include "../../../src/memory alloc/allocator.h"
#include "../../../src/memory alloc/memory_alloc.h"

void setUp(void) {}
void tearDown(void) {}

void test_standard_filter_passthrough() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"hello world foo\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    field_value* fv = vec_arena_get(fields, 0);
    vec_arena* tokens = whitespace_tokenize(fv, alloc);

    vec_arena* result = standard_filter(tokens);

    TEST_ASSERT_EQUAL_PTR(tokens, result);
    TEST_ASSERT_EQUAL_INT(3, result->size);

    token* t0 = vec_arena_get(result, 0);
    token* t1 = vec_arena_get(result, 1);
    token* t2 = vec_arena_get(result, 2);
    TEST_ASSERT_EQUAL_STRING("hello", t0->text.string);
    TEST_ASSERT_EQUAL_STRING("world", t1->text.string);
    TEST_ASSERT_EQUAL_STRING("foo", t2->text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_standard_filter_passthrough);
    return UNITY_END();
}
