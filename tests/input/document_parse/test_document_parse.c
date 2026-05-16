#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../include/unity/src/unity.h"
#include "../../../src/input/document_parse/document_parse.h"
#include "../../../src/memory alloc/allocator.h"
#include "../../../src/memory alloc/memory_alloc.h"

void setUp(void) {}
void tearDown(void) {}

// ============================================================================
// crawl_through_attributes tests
// ============================================================================

void test_single_string_field() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"hello world\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(1, fields->size);

    field_value* fv = vec_arena_get(fields, 0);
    TEST_ASSERT_EQUAL_STRING("title", fv->field_path.string);
    TEST_ASSERT_EQUAL_STRING("hello world", fv->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_multiple_string_fields() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"hello\", \"body\": \"world\"}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(2, fields->size);

    field_value* fv0 = vec_arena_get(fields, 0);
    field_value* fv1 = vec_arena_get(fields, 1);

    TEST_ASSERT_EQUAL_STRING("title", fv0->field_path.string);
    TEST_ASSERT_EQUAL_STRING("hello", fv0->raw_text.string);

    TEST_ASSERT_EQUAL_STRING("body", fv1->field_path.string);
    TEST_ASSERT_EQUAL_STRING("world", fv1->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_nested_object() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"user\": {\"name\": \"john doe\"}}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(1, fields->size);

    field_value* fv = vec_arena_get(fields, 0);
    TEST_ASSERT_EQUAL_STRING("user.name", fv->field_path.string);
    TEST_ASSERT_EQUAL_STRING("john doe", fv->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_deeply_nested_object() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"a\": {\"b\": {\"c\": \"deep\"}}}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(1, fields->size);

    field_value* fv = vec_arena_get(fields, 0);
    TEST_ASSERT_EQUAL_STRING("a.b.c", fv->field_path.string);
    TEST_ASSERT_EQUAL_STRING("deep", fv->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_number_field() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"price\": 42.5}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(1, fields->size);

    field_value* fv = vec_arena_get(fields, 0);
    TEST_ASSERT_EQUAL_STRING("price", fv->field_path.string);
    TEST_ASSERT_EQUAL_STRING("42.500000", fv->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_array_of_strings() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"tags\": [\"foo\", \"bar\"]}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(2, fields->size);

    field_value* fv0 = vec_arena_get(fields, 0);
    field_value* fv1 = vec_arena_get(fields, 1);

    TEST_ASSERT_EQUAL_STRING("tags.0", fv0->field_path.string);
    TEST_ASSERT_EQUAL_STRING("foo", fv0->raw_text.string);

    TEST_ASSERT_EQUAL_STRING("tags.1", fv1->field_path.string);
    TEST_ASSERT_EQUAL_STRING("bar", fv1->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_mixed_document() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"title\": \"search engine\", \"views\": 100, \"meta\": {\"author\": \"jane\"}}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(3, fields->size);

    field_value* fv0 = vec_arena_get(fields, 0);
    field_value* fv1 = vec_arena_get(fields, 1);
    field_value* fv2 = vec_arena_get(fields, 2);

    TEST_ASSERT_EQUAL_STRING("title", fv0->field_path.string);
    TEST_ASSERT_EQUAL_STRING("search engine", fv0->raw_text.string);

    TEST_ASSERT_EQUAL_STRING("views", fv1->field_path.string);
    TEST_ASSERT_EQUAL_STRING("100.000000", fv1->raw_text.string);

    TEST_ASSERT_EQUAL_STRING("meta.author", fv2->field_path.string);
    TEST_ASSERT_EQUAL_STRING("jane", fv2->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_invalid_json() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{broken json!!!";
    vec_arena* fields = crawl_through_attributes(json, alloc);
    TEST_ASSERT_NULL(fields);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_empty_object() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(0, fields->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_array_of_objects() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    char json[] = "{\"items\": [{\"name\": \"alpha\"}, {\"name\": \"beta\"}]}";
    vec_arena* fields = crawl_through_attributes(json, alloc);

    TEST_ASSERT_NOT_NULL(fields);
    TEST_ASSERT_EQUAL_INT(2, fields->size);

    field_value* fv0 = vec_arena_get(fields, 0);
    field_value* fv1 = vec_arena_get(fields, 1);

    TEST_ASSERT_EQUAL_STRING("items.0.name", fv0->field_path.string);
    TEST_ASSERT_EQUAL_STRING("alpha", fv0->raw_text.string);

    TEST_ASSERT_EQUAL_STRING("items.1.name", fv1->field_path.string);
    TEST_ASSERT_EQUAL_STRING("beta", fv1->raw_text.string);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_single_string_field);
    RUN_TEST(test_multiple_string_fields);
    RUN_TEST(test_nested_object);
    RUN_TEST(test_deeply_nested_object);
    RUN_TEST(test_number_field);
    RUN_TEST(test_array_of_strings);
    RUN_TEST(test_mixed_document);
    RUN_TEST(test_invalid_json);
    RUN_TEST(test_empty_object);
    RUN_TEST(test_array_of_objects);
    return UNITY_END();
}
