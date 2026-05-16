#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../include/unity/src/unity.h"
#include "../../src/index/seg_writer.h"
#include "../../src/segment/segment.h"

static seg_writer* writer;
static buffer_std* seg_buf;
static const uint8_t* seg;

void setUp(void) {
    writer = seg_writer_create(16);
}

void tearDown(void) {
    if (seg_buf) { buffer_std_free(seg_buf); seg_buf = NULL; }
    seg = NULL;
    if (writer) { seg_writer_destroy(writer); writer = NULL; }
}

static void ingest_and_bake(char* jsons[], uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        seg_writer_add_document(writer, jsons[i]);
    }
    seg_buf = seg_writer_bake(writer);
    TEST_ASSERT_NOT_NULL(seg_buf);
    seg = seg_buf->data;
}

// ============================================================================
// Header
// ============================================================================

void test_segment_header_single_doc(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    TEST_ASSERT_EQUAL_UINT32(1, segment_doc_count(seg));
    TEST_ASSERT_EQUAL_UINT32(1, segment_field_count(seg));
}

void test_segment_header_multi_doc_multi_field(void) {
    char* docs[] = {
        "{\"title\": \"hello\", \"body\": \"some text\"}",
        "{\"title\": \"world\"}",
        "{\"body\": \"more text\", \"tag\": \"news\"}"
    };
    ingest_and_bake(docs, 3);

    TEST_ASSERT_EQUAL_UINT32(3, segment_doc_count(seg));
    TEST_ASSERT_EQUAL_UINT32(3, segment_field_count(seg));
}

// ============================================================================
// Field lookup
// ============================================================================

void test_segment_find_field(void) {
    char* docs[] = { "{\"title\": \"hello\", \"body\": \"world\"}" };
    ingest_and_bake(docs, 1);

    size_t title_off = segment_find_field(seg, "title");
    size_t body_off  = segment_find_field(seg, "body");
    size_t bad_off   = segment_find_field(seg, "nonexistent");

    TEST_ASSERT_NOT_EQUAL(0, title_off);
    TEST_ASSERT_NOT_EQUAL(0, body_off);
    TEST_ASSERT_EQUAL(0, bad_off);

    // Verify field paths
    uint32_t len;
    const char* path = segment_field_path(seg, title_off, &len);
    TEST_ASSERT_EQUAL_UINT32(5, len);
    TEST_ASSERT_EQUAL_INT(0, memcmp(path, "title", 5));

    path = segment_field_path(seg, body_off, &len);
    TEST_ASSERT_EQUAL_UINT32(4, len);
    TEST_ASSERT_EQUAL_INT(0, memcmp(path, "body", 4));
}

void test_segment_field_term_count(void) {
    // "hello world" = 2 unique terms in title
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    size_t field_off = segment_find_field(seg, "title");
    TEST_ASSERT_NOT_EQUAL(0, field_off);
    TEST_ASSERT_EQUAL_UINT32(2, segment_field_term_count(seg, field_off));
}

// ============================================================================
// Term lookup
// ============================================================================

void test_segment_find_term(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    size_t field_off = segment_find_field(seg, "title");
    TEST_ASSERT_NOT_EQUAL(0, field_off);

    size_t hello_off = segment_field_find_term(seg, field_off, "hello");
    size_t world_off = segment_field_find_term(seg, field_off, "world");
    size_t bad_off   = segment_field_find_term(seg, field_off, "missing");

    TEST_ASSERT_NOT_EQUAL(0, hello_off);
    TEST_ASSERT_NOT_EQUAL(0, world_off);
    TEST_ASSERT_EQUAL(0, bad_off);

    // Verify term text
    uint32_t len;
    const char* text = segment_term_text(seg, hello_off, &len);
    TEST_ASSERT_EQUAL_UINT32(5, len);
    TEST_ASSERT_EQUAL_INT(0, memcmp(text, "hello", 5));
}

// ============================================================================
// Posting iteration
// ============================================================================

void test_segment_single_posting(void) {
    // doc 0: "hello world" — term "hello" has 1 posting, doc_id=0, position=1 (1-based)
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    size_t field_off = segment_find_field(seg, "title");
    size_t term_off  = segment_field_find_term(seg, field_off, "hello");

    TEST_ASSERT_EQUAL_UINT32(1, segment_term_posting_count(seg, term_off));

    size_t post_off = segment_term_first_posting(seg, term_off);
    TEST_ASSERT_EQUAL_UINT32(0, segment_posting_doc_id(seg, post_off));
    TEST_ASSERT_EQUAL_UINT32(1, segment_posting_position_count(seg, post_off));
    TEST_ASSERT_EQUAL_UINT32(1, segment_posting_position_at(seg, post_off, 0));
}

void test_segment_term_in_multiple_docs(void) {
    // "hello" appears in doc 0 and doc 1
    char* docs[] = {
        "{\"title\": \"hello world\"}",
        "{\"title\": \"hello there\"}"
    };
    ingest_and_bake(docs, 2);

    size_t field_off = segment_find_field(seg, "title");
    size_t term_off  = segment_field_find_term(seg, field_off, "hello");

    TEST_ASSERT_EQUAL_UINT32(2, segment_term_posting_count(seg, term_off));

    size_t post_off = segment_term_first_posting(seg, term_off);
    TEST_ASSERT_EQUAL_UINT32(0, segment_posting_doc_id(seg, post_off));

    post_off = segment_posting_next(seg, post_off);
    TEST_ASSERT_EQUAL_UINT32(1, segment_posting_doc_id(seg, post_off));
}

void test_segment_positions(void) {
    // "hello hello hello" — term "hello" in doc 0 at positions 1, 2, 3 (1-based)
    char* docs[] = { "{\"title\": \"hello hello hello\"}" };
    ingest_and_bake(docs, 1);

    size_t field_off = segment_find_field(seg, "title");
    size_t term_off  = segment_field_find_term(seg, field_off, "hello");

    TEST_ASSERT_EQUAL_UINT32(1, segment_term_posting_count(seg, term_off));

    size_t post_off = segment_term_first_posting(seg, term_off);
    TEST_ASSERT_EQUAL_UINT32(3, segment_posting_position_count(seg, post_off));
    TEST_ASSERT_EQUAL_UINT32(1, segment_posting_position_at(seg, post_off, 0));
    TEST_ASSERT_EQUAL_UINT32(2, segment_posting_position_at(seg, post_off, 1));
    TEST_ASSERT_EQUAL_UINT32(3, segment_posting_position_at(seg, post_off, 2));
}

// ============================================================================
// Nested fields
// ============================================================================

void test_segment_nested_field(void) {
    char* docs[] = { "{\"user\": {\"name\": \"alice\"}}" };
    ingest_and_bake(docs, 1);

    size_t field_off = segment_find_field(seg, "user.name");
    TEST_ASSERT_NOT_EQUAL(0, field_off);

    size_t term_off = segment_field_find_term(seg, field_off, "alice");
    TEST_ASSERT_NOT_EQUAL(0, term_off);

    size_t post_off = segment_term_first_posting(seg, term_off);
    TEST_ASSERT_EQUAL_UINT32(0, segment_posting_doc_id(seg, post_off));
}

// ============================================================================
// Full walk: multi-doc, multi-field, verify all postings
// ============================================================================

void test_segment_full_walk(void) {
    char* docs[] = {
        "{\"title\": \"quick brown fox\"}",
        "{\"title\": \"quick red car\"}",
        "{\"title\": \"slow brown dog\"}"
    };
    ingest_and_bake(docs, 3);

    TEST_ASSERT_EQUAL_UINT32(3, segment_doc_count(seg));

    size_t field_off = segment_find_field(seg, "title");

    // "quick" in docs 0, 1
    size_t term_off = segment_field_find_term(seg, field_off, "quick");
    TEST_ASSERT_EQUAL_UINT32(2, segment_term_posting_count(seg, term_off));
    size_t p = segment_term_first_posting(seg, term_off);
    TEST_ASSERT_EQUAL_UINT32(0, segment_posting_doc_id(seg, p));
    p = segment_posting_next(seg, p);
    TEST_ASSERT_EQUAL_UINT32(1, segment_posting_doc_id(seg, p));

    // "brown" in docs 0, 2
    term_off = segment_field_find_term(seg, field_off, "brown");
    TEST_ASSERT_EQUAL_UINT32(2, segment_term_posting_count(seg, term_off));
    p = segment_term_first_posting(seg, term_off);
    TEST_ASSERT_EQUAL_UINT32(0, segment_posting_doc_id(seg, p));
    p = segment_posting_next(seg, p);
    TEST_ASSERT_EQUAL_UINT32(2, segment_posting_doc_id(seg, p));

    // "fox" only in doc 0
    term_off = segment_field_find_term(seg, field_off, "fox");
    TEST_ASSERT_EQUAL_UINT32(1, segment_term_posting_count(seg, term_off));
    p = segment_term_first_posting(seg, term_off);
    TEST_ASSERT_EQUAL_UINT32(0, segment_posting_doc_id(seg, p));
    TEST_ASSERT_EQUAL_UINT32(3, segment_posting_position_at(seg, p, 0)); // position 3 (1-based)
}

// ============================================================================
// Skip data
// ============================================================================

void test_segment_skip_count_zero_for_small_terms(void) {
    char* docs[] = { "{\"title\": \"hello world\"}" };
    ingest_and_bake(docs, 1);

    size_t field_off = segment_find_field(seg, "title");
    size_t term_off  = segment_field_find_term(seg, field_off, "hello");

    TEST_ASSERT_EQUAL_UINT32(0, segment_term_skip_count(seg, term_off));
    // skip_to should return 0 (no skip entries to use)
    TEST_ASSERT_EQUAL(0, segment_term_skip_to(seg, term_off, 0, NULL));
}

void test_segment_skip_data_with_many_docs(void) {
    // 200 docs, each with {"title": "common unique_N"}
    // "common" will have 200 postings → skip_count = (200-1)/128 = 1
    // skip[0] points to posting 128 (doc_id=128)
    uint32_t doc_count = 200;
    char* docs[200];
    char bufs[200][64];
    for (uint32_t i = 0; i < doc_count; i++) {
        snprintf(bufs[i], sizeof(bufs[i]), "{\"title\": \"common unique%u\"}", i);
        docs[i] = bufs[i];
    }
    ingest_and_bake(docs, doc_count);

    TEST_ASSERT_EQUAL_UINT32(doc_count, segment_doc_count(seg));

    size_t field_off = segment_find_field(seg, "title");
    TEST_ASSERT_NOT_EQUAL(0, field_off);

    size_t term_off = segment_field_find_term(seg, field_off, "common");
    TEST_ASSERT_NOT_EQUAL(0, term_off);
    TEST_ASSERT_EQUAL_UINT32(doc_count, segment_term_posting_count(seg, term_off));
    TEST_ASSERT_EQUAL_UINT32(1, segment_term_skip_count(seg, term_off));

    // skip_to(doc_id=100) → 0 (skip[0] is doc 128, too far)
    TEST_ASSERT_EQUAL(0, segment_term_skip_to(seg, term_off, 100, NULL));

    // skip_to(doc_id=128) → offset to posting for doc 128
    size_t skip_off = segment_term_skip_to(seg, term_off, 128, NULL);
    TEST_ASSERT_NOT_EQUAL(0, skip_off);
    TEST_ASSERT_EQUAL_UINT32(128, segment_posting_doc_id(seg, skip_off));

    // skip_to(doc_id=199) → same skip point (only one skip entry)
    size_t skip_off2 = segment_term_skip_to(seg, term_off, 199, NULL);
    TEST_ASSERT_EQUAL(skip_off, skip_off2);

    // Verify we can still iterate all postings from the start
    size_t p = segment_term_first_posting(seg, term_off);
    for (uint32_t i = 0; i < doc_count; i++) {
        TEST_ASSERT_EQUAL_UINT32(i, segment_posting_doc_id(seg, p));
        p = segment_posting_next(seg, p);
    }

    // Verify iteration from skip point reaches doc 199
    p = skip_off;
    for (uint32_t i = 128; i < doc_count; i++) {
        TEST_ASSERT_EQUAL_UINT32(i, segment_posting_doc_id(seg, p));
        p = segment_posting_next(seg, p);
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_segment_header_single_doc);
    RUN_TEST(test_segment_header_multi_doc_multi_field);
    RUN_TEST(test_segment_find_field);
    RUN_TEST(test_segment_field_term_count);
    RUN_TEST(test_segment_find_term);
    RUN_TEST(test_segment_single_posting);
    RUN_TEST(test_segment_term_in_multiple_docs);
    RUN_TEST(test_segment_positions);
    RUN_TEST(test_segment_nested_field);
    RUN_TEST(test_segment_full_walk);
    RUN_TEST(test_segment_skip_count_zero_for_small_terms);
    RUN_TEST(test_segment_skip_data_with_many_docs);
    return UNITY_END();
}
