#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../include/unity/src/unity.h"
#include "../../src/query/query_parse.h"
#include "../../src/memory alloc/allocator.h"
#include "../../src/memory alloc/memory_alloc.h"

void setUp(void) {}
void tearDown(void) {}

#define ARENA_SETUP() \
    mem_alloc_manager* mem = mem_alloc_manager_construct(); \
    allocator* alloc = allocator_create_arena(mem)

#define ARENA_TEARDOWN() \
    allocator_destroy(alloc); \
    mem_alloc_manager_destroy(mem)

// ============================================================================
// Leaf queries
// ============================================================================

void test_term_query() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"term\": {\"title\": \"hello\"}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_UINT32(QUERY_TERM, root->query_type);
    TEST_ASSERT_EQUAL_STRING("title", root->field.string);
    TEST_ASSERT_EQUAL_UINT32(5, root->field.len);
    TEST_ASSERT_EQUAL_STRING("hello", root->raw_text.string);
    TEST_ASSERT_EQUAL_UINT32(5, root->raw_text.len);
    TEST_ASSERT_NULL(root->analyzed_text.string);
    TEST_ASSERT_EQUAL_INT(0, root->must->size);
    TEST_ASSERT_EQUAL_INT(0, root->should->size);
    TEST_ASSERT_EQUAL_INT(0, root->must_not->size);

    ARENA_TEARDOWN();
}

void test_match_query() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"match\": {\"body\": \"hello world\"}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_UINT32(QUERY_MATCH, root->query_type);
    TEST_ASSERT_EQUAL_STRING("body", root->field.string);
    TEST_ASSERT_EQUAL_STRING("hello world", root->raw_text.string);
    TEST_ASSERT_EQUAL_UINT32(11, root->raw_text.len);
    TEST_ASSERT_NULL(root->analyzed_text.string);

    ARENA_TEARDOWN();
}

void test_match_phrase_query() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"match_phrase\": {\"body\": \"hello world\"}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_UINT32(QUERY_PHRASE, root->query_type);
    TEST_ASSERT_EQUAL_STRING("body", root->field.string);
    TEST_ASSERT_EQUAL_STRING("hello world", root->raw_text.string);
    TEST_ASSERT_NULL(root->analyzed_text.string);

    ARENA_TEARDOWN();
}

// ============================================================================
// Bool queries
// ============================================================================

void test_bool_node_has_blank_strings() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"bool\": {}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_UINT32(QUERY_BOOL, root->query_type);
    // bool nodes leave all three str fields blank — `string == NULL` is the absent sentinel
    TEST_ASSERT_NULL(root->field.string);
    TEST_ASSERT_NULL(root->raw_text.string);
    TEST_ASSERT_NULL(root->analyzed_text.string);
    TEST_ASSERT_EQUAL_INT(0, root->must->size);
    TEST_ASSERT_EQUAL_INT(0, root->should->size);
    TEST_ASSERT_EQUAL_INT(0, root->must_not->size);

    ARENA_TEARDOWN();
}

void test_bool_must_single_object() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"bool\": {\"must\": {\"term\": {\"a\": \"x\"}}}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_UINT32(QUERY_BOOL, root->query_type);
    TEST_ASSERT_EQUAL_INT(1, root->must->size);
    TEST_ASSERT_EQUAL_INT(0, root->should->size);
    TEST_ASSERT_EQUAL_INT(0, root->must_not->size);

    query_node* child = vec_arena_get(root->must, 0);
    TEST_ASSERT_EQUAL_UINT32(QUERY_TERM, child->query_type);
    TEST_ASSERT_EQUAL_STRING("a", child->field.string);
    TEST_ASSERT_EQUAL_STRING("x", child->raw_text.string);

    ARENA_TEARDOWN();
}

void test_bool_must_array() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"bool\": {\"must\": ["
                  "{\"term\": {\"a\": \"x\"}},"
                  "{\"term\": {\"b\": \"y\"}},"
                  "{\"term\": {\"c\": \"z\"}}"
                  "]}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_INT(3, root->must->size);

    query_node* c0 = vec_arena_get(root->must, 0);
    query_node* c1 = vec_arena_get(root->must, 1);
    query_node* c2 = vec_arena_get(root->must, 2);

    TEST_ASSERT_EQUAL_STRING("a", c0->field.string);
    TEST_ASSERT_EQUAL_STRING("x", c0->raw_text.string);
    TEST_ASSERT_EQUAL_STRING("b", c1->field.string);
    TEST_ASSERT_EQUAL_STRING("y", c1->raw_text.string);
    TEST_ASSERT_EQUAL_STRING("c", c2->field.string);
    TEST_ASSERT_EQUAL_STRING("z", c2->raw_text.string);

    ARENA_TEARDOWN();
}

void test_bool_all_three_clauses() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"bool\": {"
                  "\"must\":     {\"term\":  {\"f1\": \"v1\"}},"
                  "\"should\":   {\"match\": {\"f2\": \"v2\"}},"
                  "\"must_not\": {\"term\":  {\"f3\": \"v3\"}}"
                  "}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_INT(1, root->must->size);
    TEST_ASSERT_EQUAL_INT(1, root->should->size);
    TEST_ASSERT_EQUAL_INT(1, root->must_not->size);

    query_node* m  = vec_arena_get(root->must, 0);
    query_node* s  = vec_arena_get(root->should, 0);
    query_node* mn = vec_arena_get(root->must_not, 0);

    TEST_ASSERT_EQUAL_UINT32(QUERY_TERM, m->query_type);
    TEST_ASSERT_EQUAL_STRING("f1", m->field.string);
    TEST_ASSERT_EQUAL_STRING("v1", m->raw_text.string);

    TEST_ASSERT_EQUAL_UINT32(QUERY_MATCH, s->query_type);
    TEST_ASSERT_EQUAL_STRING("f2", s->field.string);
    TEST_ASSERT_EQUAL_STRING("v2", s->raw_text.string);

    TEST_ASSERT_EQUAL_UINT32(QUERY_TERM, mn->query_type);
    TEST_ASSERT_EQUAL_STRING("f3", mn->field.string);
    TEST_ASSERT_EQUAL_STRING("v3", mn->raw_text.string);

    ARENA_TEARDOWN();
}

void test_bool_nested() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"bool\": {\"must\": {\"bool\": {\"should\": ["
                  "{\"term\": {\"a\": \"1\"}},"
                  "{\"term\": {\"b\": \"2\"}}"
                  "]}}}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_UINT32(QUERY_BOOL, root->query_type);
    TEST_ASSERT_EQUAL_INT(1, root->must->size);

    query_node* inner = vec_arena_get(root->must, 0);
    TEST_ASSERT_EQUAL_UINT32(QUERY_BOOL, inner->query_type);
    TEST_ASSERT_EQUAL_INT(0, inner->must->size);
    TEST_ASSERT_EQUAL_INT(2, inner->should->size);
    TEST_ASSERT_EQUAL_INT(0, inner->must_not->size);

    query_node* leaf0 = vec_arena_get(inner->should, 0);
    query_node* leaf1 = vec_arena_get(inner->should, 1);
    TEST_ASSERT_EQUAL_STRING("a", leaf0->field.string);
    TEST_ASSERT_EQUAL_STRING("1", leaf0->raw_text.string);
    TEST_ASSERT_EQUAL_STRING("b", leaf1->field.string);
    TEST_ASSERT_EQUAL_STRING("2", leaf1->raw_text.string);

    ARENA_TEARDOWN();
}

void test_bool_empty_array_clause() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"bool\": {\"must\": []}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_UINT32(QUERY_BOOL, root->query_type);
    TEST_ASSERT_EQUAL_INT(0, root->must->size);

    ARENA_TEARDOWN();
}

// ============================================================================
// Memory ownership: strings must survive cJSON_Delete inside parse_query
// ============================================================================

void test_strings_outlive_cjson_delete() {
    // parse_query calls cJSON_Delete before returning. If parse_leaf failed
    // to copy strings into the arena, we'd be reading freed cJSON storage here.
    // Long strings make a stale read more likely to misbehave than short ones.
    ARENA_SETUP();
    char json[] = "{\"query\": {\"term\": {"
                  "\"a_reasonably_long_field_name\": "
                  "\"a_reasonably_long_value_payload\""
                  "}}}";
    query_node* root = parse_query(json, alloc);

    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_STRING("a_reasonably_long_field_name", root->field.string);
    TEST_ASSERT_EQUAL_STRING("a_reasonably_long_value_payload", root->raw_text.string);
    TEST_ASSERT_EQUAL_UINT32(28, root->field.len);
    TEST_ASSERT_EQUAL_UINT32(31, root->raw_text.len);

    ARENA_TEARDOWN();
}

// ============================================================================
// Error cases
// ============================================================================

void test_invalid_json_returns_null() {
    ARENA_SETUP();
    char json[] = "{not valid json";
    query_node* root = parse_query(json, alloc);
    TEST_ASSERT_NULL(root);
    ARENA_TEARDOWN();
}

void test_missing_query_key_returns_null() {
    ARENA_SETUP();
    char json[] = "{\"foo\": {\"term\": {\"a\": \"b\"}}}";
    query_node* root = parse_query(json, alloc);
    TEST_ASSERT_NULL(root);
    ARENA_TEARDOWN();
}

void test_unknown_node_type_returns_null() {
    ARENA_SETUP();
    char json[] = "{\"query\": {\"frobnicate\": {\"a\": \"b\"}}}";
    query_node* root = parse_query(json, alloc);
    TEST_ASSERT_NULL(root);
    ARENA_TEARDOWN();
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_term_query);
    RUN_TEST(test_match_query);
    RUN_TEST(test_match_phrase_query);
    RUN_TEST(test_bool_node_has_blank_strings);
    RUN_TEST(test_bool_must_single_object);
    RUN_TEST(test_bool_must_array);
    RUN_TEST(test_bool_all_three_clauses);
    RUN_TEST(test_bool_nested);
    RUN_TEST(test_bool_empty_array_clause);
    RUN_TEST(test_strings_outlive_cjson_delete);
    RUN_TEST(test_invalid_json_returns_null);
    RUN_TEST(test_missing_query_key_returns_null);
    RUN_TEST(test_unknown_node_type_returns_null);
    return UNITY_END();
}
