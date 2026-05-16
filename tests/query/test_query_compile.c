#include <stdio.h>
#include <string.h>
#include "../../include/unity/src/unity.h"
#include "../../src/query/query_compile.h"
#include "../../src/query/query_parse.h"
#include "../../src/index/seg_writer.h"
#include "../../src/segment/segment.h"

// ---------------------------------------------------------------------------
// Shared test state
// ---------------------------------------------------------------------------

static seg_writer* writer;
static buffer_std* seg_buf;
static uint8_t*    seg;

// Query-side arena (separate from seg_writer's arena)
static mem_alloc_manager* query_mem;
static allocator*         query_alloc;

void setUp(void) {
    writer = seg_writer_create(16);
    query_mem = mem_alloc_manager_construct();
    query_alloc = allocator_create_arena(query_mem);
}

void tearDown(void) {
    if (query_alloc) { allocator_destroy(query_alloc); query_alloc = NULL; }
    if (query_mem)   { mem_alloc_manager_destroy(query_mem); query_mem = NULL; }
    if (seg_buf)     { buffer_std_free(seg_buf); seg_buf = NULL; }
    seg = NULL;
    if (writer)      { seg_writer_destroy(writer); writer = NULL; }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static void ingest_and_bake(char* jsons[], uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        seg_writer_add_document(writer, jsons[i]);
    }
    seg_buf = seg_writer_bake(writer);
    TEST_ASSERT_NOT_NULL(seg_buf);
    seg = seg_buf->data;
}

// Parse JSON DSL into query_node tree, compile against segment, return iterator
static query_node_iterator* compile_query(char* json) {
    query_node* root = parse_query(json, query_alloc);
    if (!root) return NULL;
    return query_compile(root, seg, query_alloc);
}

// Drain iterator from target=0, collecting doc_ids into out[]. Returns count.
static uint32_t drain_iterator(query_node_iterator* it, uint32_t* out, uint32_t max) {
    uint32_t count = 0;
    uint32_t target = 0;
    while (count < max) {
        uint32_t doc = it->advance(it, target);
        if (doc == UINT32_MAX) break;
        out[count++] = doc;
        target = doc + 1;
    }
    return count;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

void test_compile_term_found(void) {
    char* docs[] = {
        "{\"title\": \"the quick brown fox\"}",
        "{\"title\": \"the slow brown dog\"}",
        "{\"title\": \"the quick red fox\"}"
    };
    ingest_and_bake(docs, 3);

    query_node_iterator* it = compile_query(
        "{\"query\": {\"term\": {\"title\": \"fox\"}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t results[8];
    uint32_t count = drain_iterator(it, results, 8);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    TEST_ASSERT_EQUAL_UINT32(0, results[0]);
    TEST_ASSERT_EQUAL_UINT32(2, results[1]);
}

void test_compile_term_missing(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    query_node_iterator* it = compile_query(
        "{\"query\": {\"term\": {\"title\": \"nonexistent\"}}}"
    );
    TEST_ASSERT_NULL(it);
}

void test_compile_term_missing_field(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    query_node_iterator* it = compile_query(
        "{\"query\": {\"term\": {\"body\": \"hello\"}}}"
    );
    TEST_ASSERT_NULL(it);
}

void test_compile_term_case_insensitive(void) {
    // Index stores lowercase (via lowercase_filter). Query "FOX" should also lowercase.
    char* docs[] = {
        "{\"title\": \"The Quick Brown Fox\"}"
    };
    ingest_and_bake(docs, 1);

    query_node_iterator* it = compile_query(
        "{\"query\": {\"term\": {\"title\": \"FOX\"}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t doc = it->advance(it, 0);
    TEST_ASSERT_EQUAL_UINT32(0, doc);
}

void test_compile_match_multi_token(void) {
    char* docs[] = {
        "{\"title\": \"the quick brown fox\"}",
        "{\"title\": \"the slow brown dog\"}",
        "{\"title\": \"the quick red cat\"}"
    };
    ingest_and_bake(docs, 3);

    // match "fox dog" -> OR of term(fox), term(dog)
    query_node_iterator* it = compile_query(
        "{\"query\": {\"match\": {\"title\": \"fox dog\"}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t results[8];
    uint32_t count = drain_iterator(it, results, 8);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    TEST_ASSERT_EQUAL_UINT32(0, results[0]);
    TEST_ASSERT_EQUAL_UINT32(1, results[1]);
}

void test_compile_match_partial_missing(void) {
    char* docs[] = {
        "{\"title\": \"hello world\"}"
    };
    ingest_and_bake(docs, 1);

    // "hello nonexistent" -> OR(term(hello), skip(nonexistent)) -> just term(hello)
    query_node_iterator* it = compile_query(
        "{\"query\": {\"match\": {\"title\": \"hello nonexistent\"}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t doc = it->advance(it, 0);
    TEST_ASSERT_EQUAL_UINT32(0, doc);
}

void test_compile_match_all_missing(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    query_node_iterator* it = compile_query(
        "{\"query\": {\"match\": {\"title\": \"aaa bbb\"}}}"
    );
    TEST_ASSERT_NULL(it);
}

void test_compile_phrase_found(void) {
    char* docs[] = {
        "{\"title\": \"the quick brown fox\"}",
        "{\"title\": \"the brown quick fox\"}"
    };
    ingest_and_bake(docs, 2);

    // "quick brown" should only match doc 0 (consecutive positions)
    query_node_iterator* it = compile_query(
        "{\"query\": {\"match_phrase\": {\"title\": \"quick brown\"}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t results[8];
    uint32_t count = drain_iterator(it, results, 8);
    TEST_ASSERT_EQUAL_UINT32(1, count);
    TEST_ASSERT_EQUAL_UINT32(0, results[0]);
}

void test_compile_phrase_not_consecutive(void) {
    char* docs[] = {
        "{\"title\": \"the brown quick fox\"}"
    };
    ingest_and_bake(docs, 1);

    // "quick fox" -> positions: quick=2, fox=3 in doc 0 -> consecutive, should match
    // "brown fox" -> positions: brown=1, fox=3 -> NOT consecutive, should NOT match
    query_node_iterator* it = compile_query(
        "{\"query\": {\"match_phrase\": {\"title\": \"brown fox\"}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t doc = it->advance(it, 0);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, doc);
}

void test_compile_phrase_missing_term(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    query_node_iterator* it = compile_query(
        "{\"query\": {\"match_phrase\": {\"title\": \"hello nonexistent\"}}}"
    );
    TEST_ASSERT_NULL(it);
}

void test_compile_bool_must(void) {
    char* docs[] = {
        "{\"title\": \"quick brown fox\"}",
        "{\"title\": \"quick red dog\"}",
        "{\"title\": \"slow brown fox\"}"
    };
    ingest_and_bake(docs, 3);

    // must: quick AND fox -> docs 0, 1 have quick; docs 0, 2 have fox -> intersection = doc 0
    query_node_iterator* it = compile_query(
        "{\"query\": {\"bool\": {\"must\": ["
        "  {\"term\": {\"title\": \"quick\"}},"
        "  {\"term\": {\"title\": \"fox\"}}"
        "]}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t results[8];
    uint32_t count = drain_iterator(it, results, 8);
    TEST_ASSERT_EQUAL_UINT32(1, count);
    TEST_ASSERT_EQUAL_UINT32(0, results[0]);
}

void test_compile_bool_should(void) {
    char* docs[] = {
        "{\"title\": \"quick brown fox\"}",
        "{\"title\": \"slow red dog\"}",
        "{\"title\": \"slow brown cat\"}"
    };
    ingest_and_bake(docs, 3);

    // should: fox OR dog -> doc 0 (fox), doc 1 (dog)
    query_node_iterator* it = compile_query(
        "{\"query\": {\"bool\": {\"should\": ["
        "  {\"term\": {\"title\": \"fox\"}},"
        "  {\"term\": {\"title\": \"dog\"}}"
        "]}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t results[8];
    uint32_t count = drain_iterator(it, results, 8);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    TEST_ASSERT_EQUAL_UINT32(0, results[0]);
    TEST_ASSERT_EQUAL_UINT32(1, results[1]);
}

void test_compile_bool_must_not(void) {
    char* docs[] = {
        "{\"title\": \"quick brown fox\"}",
        "{\"title\": \"quick red dog\"}",
        "{\"title\": \"quick brown cat\"}"
    };
    ingest_and_bake(docs, 3);

    // must: quick (all 3 docs), must_not: fox (doc 0) -> docs 1, 2
    query_node_iterator* it = compile_query(
        "{\"query\": {\"bool\": {"
        "  \"must\": {\"term\": {\"title\": \"quick\"}},"
        "  \"must_not\": {\"term\": {\"title\": \"fox\"}}"
        "}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t results[8];
    uint32_t count = drain_iterator(it, results, 8);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    TEST_ASSERT_EQUAL_UINT32(1, results[0]);
    TEST_ASSERT_EQUAL_UINT32(2, results[1]);
}

void test_compile_bool_must_not_only(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    // must_not alone has no positive side -> NULL
    query_node_iterator* it = compile_query(
        "{\"query\": {\"bool\": {\"must_not\": {\"term\": {\"title\": \"hello\"}}}}}"
    );
    TEST_ASSERT_NULL(it);
}

void test_compile_bool_nested(void) {
    char* docs[] = {
        "{\"title\": \"quick brown fox\"}",
        "{\"title\": \"quick red dog\"}",
        "{\"title\": \"slow brown fox\"}",
        "{\"title\": \"slow red cat\"}"
    };
    ingest_and_bake(docs, 4);

    // must: bool(should: [quick, brown]) AND term(fox)
    // bool(should: quick OR brown) -> docs 0,1,2 (doc 3 has neither quick nor brown... wait, doc 3 has "slow red cat")
    // term(fox) -> docs 0, 2
    // AND -> docs 0, 2
    query_node_iterator* it = compile_query(
        "{\"query\": {\"bool\": {\"must\": ["
        "  {\"bool\": {\"should\": [{\"term\": {\"title\": \"quick\"}}, {\"term\": {\"title\": \"brown\"}}]}},"
        "  {\"term\": {\"title\": \"fox\"}}"
        "]}}}"
    );
    TEST_ASSERT_NOT_NULL(it);

    uint32_t results[8];
    uint32_t count = drain_iterator(it, results, 8);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    TEST_ASSERT_EQUAL_UINT32(0, results[0]);
    TEST_ASSERT_EQUAL_UINT32(2, results[1]);
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void run_all_tests_query_compile(void) {
    RUN_TEST(test_compile_term_found);
    RUN_TEST(test_compile_term_missing);
    RUN_TEST(test_compile_term_missing_field);
    RUN_TEST(test_compile_term_case_insensitive);
    RUN_TEST(test_compile_match_multi_token);
    RUN_TEST(test_compile_match_partial_missing);
    RUN_TEST(test_compile_match_all_missing);
    RUN_TEST(test_compile_phrase_found);
    RUN_TEST(test_compile_phrase_not_consecutive);
    RUN_TEST(test_compile_phrase_missing_term);
    RUN_TEST(test_compile_bool_must);
    RUN_TEST(test_compile_bool_should);
    RUN_TEST(test_compile_bool_must_not);
    RUN_TEST(test_compile_bool_must_not_only);
    RUN_TEST(test_compile_bool_nested);
}

int main(void) {
    UNITY_BEGIN();
    run_all_tests_query_compile();
    return UNITY_END();
}
