#include <stdio.h>
#include <string.h>
#include "../../include/unity/src/unity.h"
#include "../../src/query/seg_reader.h"
#include "../../src/index/seg_writer.h"
#include "../../src/segment/segment.h"

void setUp(void) {}
void tearDown(void) {}

// ---------------------------------------------------------------------------
// Helpers: build segments via seg_writer for tests
// ---------------------------------------------------------------------------

static buffer_std* build_segment(char* jsons[], uint32_t count) {
    seg_writer* writer = seg_writer_create(16);
    for (uint32_t i = 0; i < count; i++) {
        seg_writer_add_document(writer, jsons[i]);
    }
    buffer_std* buf = seg_writer_bake(writer);
    seg_writer_destroy(writer);
    return buf;
}

// ============================================================================
// Single segment
// ============================================================================

void test_seg_reader_term_single_segment(void) {
    char* docs[] = {
        "{\"title\": \"quick brown fox\"}",
        "{\"title\": \"lazy dog\"}",
        "{\"title\": \"quick red fox\"}"
    };
    buffer_std* buf = build_segment(docs, 3);
    uint8_t* segments[] = { buf->data };

    seg_reader* reader = seg_reader_create();
    char query[] = "{\"query\": {\"term\": {\"title\": \"quick\"}}}";
    query_result* result = seg_reader_execute(reader, query, segments, 1);

    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_UINT32(2, result->total_hits);

    query_hit* h0 = (query_hit*)vec_std_get(result->hits, 0);
    query_hit* h1 = (query_hit*)vec_std_get(result->hits, 1);
    TEST_ASSERT_EQUAL_UINT32(0, h0->doc_id);
    TEST_ASSERT_EQUAL_UINT32(2, h1->doc_id);

    query_result_destroy(result);
    seg_reader_destroy(reader);
    buffer_std_free(buf);
}

void test_seg_reader_no_match(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    buffer_std* buf = build_segment(docs, 1);
    uint8_t* segments[] = { buf->data };

    seg_reader* reader = seg_reader_create();
    char query[] = "{\"query\": {\"term\": {\"title\": \"nonexistent\"}}}";
    query_result* result = seg_reader_execute(reader, query, segments, 1);

    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_UINT32(0, result->total_hits);

    query_result_destroy(result);
    seg_reader_destroy(reader);
    buffer_std_free(buf);
}

void test_seg_reader_invalid_query(void) {
    char* docs[] = { "{\"title\": \"hello\"}" };
    buffer_std* buf = build_segment(docs, 1);
    uint8_t* segments[] = { buf->data };

    seg_reader* reader = seg_reader_create();
    char query[] = "{not valid json";
    query_result* result = seg_reader_execute(reader, query, segments, 1);

    TEST_ASSERT_NULL(result);

    seg_reader_destroy(reader);
    buffer_std_free(buf);
}

// ============================================================================
// Multiple segments
// ============================================================================

void test_seg_reader_across_two_segments(void) {
    char* docs_a[] = {
        "{\"title\": \"fox jumps\"}",
        "{\"title\": \"dog sleeps\"}"
    };
    char* docs_b[] = {
        "{\"title\": \"fox runs\"}",
        "{\"title\": \"cat sits\"}",
        "{\"title\": \"fox hides\"}"
    };
    buffer_std* buf_a = build_segment(docs_a, 2);
    buffer_std* buf_b = build_segment(docs_b, 3);
    uint8_t* segments[] = { buf_a->data, buf_b->data };

    seg_reader* reader = seg_reader_create();
    char query[] = "{\"query\": {\"term\": {\"title\": \"fox\"}}}";
    query_result* result = seg_reader_execute(reader, query, segments, 2);

    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_UINT32(3, result->total_hits);

    // Hits: seg_a doc 0, seg_b doc 0, seg_b doc 2
    query_hit* h0 = (query_hit*)vec_std_get(result->hits, 0);
    TEST_ASSERT_EQUAL_PTR(buf_a->data, h0->segment_data);
    TEST_ASSERT_EQUAL_UINT32(0, h0->doc_id);

    query_hit* h1 = (query_hit*)vec_std_get(result->hits, 1);
    TEST_ASSERT_EQUAL_PTR(buf_b->data, h1->segment_data);
    TEST_ASSERT_EQUAL_UINT32(0, h1->doc_id);

    query_hit* h2 = (query_hit*)vec_std_get(result->hits, 2);
    TEST_ASSERT_EQUAL_PTR(buf_b->data, h2->segment_data);
    TEST_ASSERT_EQUAL_UINT32(2, h2->doc_id);

    query_result_destroy(result);
    seg_reader_destroy(reader);
    buffer_std_free(buf_a);
    buffer_std_free(buf_b);
}

void test_seg_reader_match_absent_in_one_segment(void) {
    char* docs_a[] = { "{\"title\": \"alpha beta\"}" };
    char* docs_b[] = { "{\"title\": \"gamma delta\"}" };
    buffer_std* buf_a = build_segment(docs_a, 1);
    buffer_std* buf_b = build_segment(docs_b, 1);
    uint8_t* segments[] = { buf_a->data, buf_b->data };

    seg_reader* reader = seg_reader_create();
    char query[] = "{\"query\": {\"term\": {\"title\": \"alpha\"}}}";
    query_result* result = seg_reader_execute(reader, query, segments, 2);

    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_UINT32(1, result->total_hits);

    query_hit* h0 = (query_hit*)vec_std_get(result->hits, 0);
    TEST_ASSERT_EQUAL_PTR(buf_a->data, h0->segment_data);
    TEST_ASSERT_EQUAL_UINT32(0, h0->doc_id);

    query_result_destroy(result);
    seg_reader_destroy(reader);
    buffer_std_free(buf_a);
    buffer_std_free(buf_b);
}

// ============================================================================
// Zero segments
// ============================================================================

void test_seg_reader_zero_segments(void) {
    seg_reader* reader = seg_reader_create();
    char query[] = "{\"query\": {\"term\": {\"title\": \"hello\"}}}";
    query_result* result = seg_reader_execute(reader, query, NULL, 0);

    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_UINT32(0, result->total_hits);

    query_result_destroy(result);
    seg_reader_destroy(reader);
}

// ============================================================================
// Bool query across segments
// ============================================================================

void test_seg_reader_bool_across_segments(void) {
    char* docs_a[] = {
        "{\"title\": \"quick brown fox\"}",
        "{\"title\": \"quick lazy dog\"}"
    };
    char* docs_b[] = {
        "{\"title\": \"quick brown cat\"}",
        "{\"title\": \"slow brown fox\"}"
    };
    buffer_std* buf_a = build_segment(docs_a, 2);
    buffer_std* buf_b = build_segment(docs_b, 2);
    uint8_t* segments[] = { buf_a->data, buf_b->data };

    seg_reader* reader = seg_reader_create();
    // must: quick AND brown
    char query[] = "{\"query\": {\"bool\": {\"must\": ["
                   "{\"term\": {\"title\": \"quick\"}},"
                   "{\"term\": {\"title\": \"brown\"}}"
                   "]}}}";
    query_result* result = seg_reader_execute(reader, query, segments, 2);

    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_UINT32(2, result->total_hits);

    // seg_a doc 0 ("quick brown fox") and seg_b doc 0 ("quick brown cat")
    query_hit* h0 = (query_hit*)vec_std_get(result->hits, 0);
    TEST_ASSERT_EQUAL_PTR(buf_a->data, h0->segment_data);
    TEST_ASSERT_EQUAL_UINT32(0, h0->doc_id);

    query_hit* h1 = (query_hit*)vec_std_get(result->hits, 1);
    TEST_ASSERT_EQUAL_PTR(buf_b->data, h1->segment_data);
    TEST_ASSERT_EQUAL_UINT32(0, h1->doc_id);

    query_result_destroy(result);
    seg_reader_destroy(reader);
    buffer_std_free(buf_a);
    buffer_std_free(buf_b);
}

// ============================================================================
// Arena reuse across sequential queries
// ============================================================================

void test_seg_reader_sequential_queries(void) {
    char* docs[] = {
        "{\"title\": \"alpha beta\"}",
        "{\"title\": \"gamma delta\"}"
    };
    buffer_std* buf = build_segment(docs, 2);
    uint8_t* segments[] = { buf->data };

    seg_reader* reader = seg_reader_create();

    // First query
    char q1[] = "{\"query\": {\"term\": {\"title\": \"alpha\"}}}";
    query_result* r1 = seg_reader_execute(reader, q1, segments, 1);
    TEST_ASSERT_NOT_NULL(r1);
    TEST_ASSERT_EQUAL_UINT32(1, r1->total_hits);
    query_result_destroy(r1);

    // Second query (arena was reset, should work cleanly)
    char q2[] = "{\"query\": {\"term\": {\"title\": \"gamma\"}}}";
    query_result* r2 = seg_reader_execute(reader, q2, segments, 1);
    TEST_ASSERT_NOT_NULL(r2);
    TEST_ASSERT_EQUAL_UINT32(1, r2->total_hits);
    query_result_destroy(r2);

    // Third query — no match
    char q3[] = "{\"query\": {\"term\": {\"title\": \"nonexistent\"}}}";
    query_result* r3 = seg_reader_execute(reader, q3, segments, 1);
    TEST_ASSERT_NOT_NULL(r3);
    TEST_ASSERT_EQUAL_UINT32(0, r3->total_hits);
    query_result_destroy(r3);

    seg_reader_destroy(reader);
    buffer_std_free(buf);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_seg_reader_term_single_segment);
    RUN_TEST(test_seg_reader_no_match);
    RUN_TEST(test_seg_reader_invalid_query);
    RUN_TEST(test_seg_reader_across_two_segments);
    RUN_TEST(test_seg_reader_match_absent_in_one_segment);
    RUN_TEST(test_seg_reader_zero_segments);
    RUN_TEST(test_seg_reader_bool_across_segments);
    RUN_TEST(test_seg_reader_sequential_queries);
    return UNITY_END();
}
