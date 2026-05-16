#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../../include/unity/src/unity.h"
#include "../../src/db/db_index.h"
#include "../../src/segment/segment.h"

void setUp(void) {}
void tearDown(void) {}

// ============================================================================
// Construction
// ============================================================================

static db_index* create_test_index(uint32_t index_worker_count) {
    db_index* idx = db_index_create(16, index_worker_count, 1);
    if (idx) idx->heartbeat_interval_ms = 50; // fast heartbeat for tests
    return idx;
}

void test_db_index_create(void) {
    db_index* idx = create_test_index(1);

    TEST_ASSERT_NOT_NULL(idx);
    TEST_ASSERT_NOT_NULL(idx->index_queue);
    TEST_ASSERT_NOT_NULL(idx->index_workers);
    TEST_ASSERT_NOT_NULL(idx->segments);
    TEST_ASSERT_EQUAL_INT32(1, idx->index_workers->size);
    TEST_ASSERT_EQUAL_UINT32(0, db_index_segment_count(idx));

    db_index_destroy(idx);
}

// ============================================================================
// Workers process queue
// ============================================================================

void test_db_index_workers_drain_queue(void) {
    db_index* idx = create_test_index(1);

    for (int i = 0; i < 5; i++) {
        char* json = strdup("{\"title\": \"hello world\"}");
        db_index_add_document(idx, json);
    }

    // Worker should drain the queue
    usleep(100000); // 100ms
    TEST_ASSERT_EQUAL_UINT32(0, locked_queue_size(idx->index_queue));

    db_index_destroy(idx);
}

void test_db_index_multiple_workers_drain_queue(void) {
    db_index* idx = create_test_index(3);

    for (int i = 0; i < 20; i++) {
        char* json = strdup("{\"title\": \"hello world\", \"body\": \"some text here\"}");
        db_index_add_document(idx, json);
    }

    usleep(200000); // 200ms
    TEST_ASSERT_EQUAL_UINT32(0, locked_queue_size(idx->index_queue));

    db_index_destroy(idx);
}

// ============================================================================
// Lifecycle
// ============================================================================

void test_db_index_create_destroy_no_docs(void) {
    db_index* idx = create_test_index(2);
    TEST_ASSERT_NOT_NULL(idx);
    db_index_destroy(idx);
}

void test_db_index_destroy_flushes_remaining(void) {
    // Workers flush remaining docs on shutdown.
    // We can't verify segment count after destroy, but this
    // exercises the full shutdown path without crashing.
    db_index* idx = create_test_index(1);

    for (int i = 0; i < 10; i++) {
        char* json = strdup("{\"title\": \"test document\"}");
        db_index_add_document(idx, json);
    }

    usleep(100000); // let worker process
    db_index_destroy(idx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_db_index_create);
    RUN_TEST(test_db_index_workers_drain_queue);
    RUN_TEST(test_db_index_multiple_workers_drain_queue);
    RUN_TEST(test_db_index_create_destroy_no_docs);
    RUN_TEST(test_db_index_destroy_flushes_remaining);
    return UNITY_END();
}
