#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../include/unity/src/unity.h"
#include "../../src/utils/fst.h"
#include "../../src/utils/utils.h"
#include "../../src/memory alloc/allocator.h"


void test_fst_builder_create() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);
    TEST_ASSERT_NOT_NULL(builder);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

void test_fst_single_term() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);
    TEST_ASSERT_NOT_NULL(builder);

    int result = fst_builder_insert(builder, "hello", 0);
    TEST_ASSERT_EQUAL_INT(1, result);

    fst* f = fst_builder_finish(builder);
    TEST_ASSERT_NOT_NULL(f);

    uint32_t ordinal;
    result = fst_lookup(f, "hello", &ordinal);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_UINT32(0, ordinal);

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

void test_fst_multiple_terms() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);
    TEST_ASSERT_NOT_NULL(builder);

    // Insert terms in lexicographic order
    fst_builder_insert(builder, "apple", 0);
    fst_builder_insert(builder, "application", 1);
    fst_builder_insert(builder, "banana", 2);
    fst_builder_insert(builder, "cherry", 3);

    fst* f = fst_builder_finish(builder);
    TEST_ASSERT_NOT_NULL(f);

    uint32_t ordinal;

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "apple", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(0, ordinal);

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "application", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(1, ordinal);

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "banana", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(2, ordinal);

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "cherry", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(3, ordinal);

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

void test_fst_lookup_not_found() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);

    fst_builder_insert(builder, "apple", 0);
    fst_builder_insert(builder, "banana", 1);

    fst* f = fst_builder_finish(builder);

    uint32_t ordinal;

    // Term not in FST
    TEST_ASSERT_EQUAL_INT(0, fst_lookup(f, "orange", &ordinal));

    // Prefix of existing term (not a complete term)
    TEST_ASSERT_EQUAL_INT(0, fst_lookup(f, "app", &ordinal));

    // Empty string
    TEST_ASSERT_EQUAL_INT(0, fst_lookup(f, "", &ordinal));

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

void test_fst_shared_prefix() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);

    // Terms with shared prefix
    fst_builder_insert(builder, "test", 0);
    fst_builder_insert(builder, "tester", 1);
    fst_builder_insert(builder, "testing", 2);
    fst_builder_insert(builder, "tests", 3);

    fst* f = fst_builder_finish(builder);

    uint32_t ordinal;

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "test", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(0, ordinal);

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "tester", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(1, ordinal);

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "testing", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(2, ordinal);

    TEST_ASSERT_EQUAL_INT(1, fst_lookup(f, "tests", &ordinal));
    TEST_ASSERT_EQUAL_UINT32(3, ordinal);

    // Non-existent term with shared prefix
    TEST_ASSERT_EQUAL_INT(0, fst_lookup(f, "tested", &ordinal));

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

// Callback context for prefix enumeration tests
typedef struct {
    char** terms;
    uint32_t* ordinals;
    int count;
    int capacity;
} prefix_enum_ctx;

bool prefix_callback(const char* term, uint32_t ordinal, void* ctx) {
    prefix_enum_ctx* pctx = (prefix_enum_ctx*)ctx;
    if (pctx->count >= pctx->capacity) {
        return false; // stop enumeration
    }
    pctx->terms[pctx->count] = strdup(term);
    pctx->ordinals[pctx->count] = ordinal;
    pctx->count++;
    return true;
}

void test_fst_prefix_enumerate() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);

    fst_builder_insert(builder, "app", 0);
    fst_builder_insert(builder, "apple", 1);
    fst_builder_insert(builder, "application", 2);
    fst_builder_insert(builder, "apply", 3);
    fst_builder_insert(builder, "banana", 4);

    fst* f = fst_builder_finish(builder);

    // Set up callback context
    char* terms[10];
    uint32_t ordinals[10];
    prefix_enum_ctx ctx = { terms, ordinals, 0, 10 };

    // Enumerate all terms starting with "app"
    int count = fst_prefix_enumerate(f, "app", prefix_callback, &ctx);

    TEST_ASSERT_EQUAL_INT(4, count);
    TEST_ASSERT_EQUAL_INT(4, ctx.count);

    // Verify we got all the "app" prefix terms
    // Note: order depends on FST traversal, but all should be present
    int found_app = 0, found_apple = 0, found_application = 0, found_apply = 0;
    for (int i = 0; i < ctx.count; i++) {
        if (strcmp(ctx.terms[i], "app") == 0) found_app = 1;
        if (strcmp(ctx.terms[i], "apple") == 0) found_apple = 1;
        if (strcmp(ctx.terms[i], "application") == 0) found_application = 1;
        if (strcmp(ctx.terms[i], "apply") == 0) found_apply = 1;
        free(ctx.terms[i]);
    }

    TEST_ASSERT_EQUAL_INT(1, found_app);
    TEST_ASSERT_EQUAL_INT(1, found_apple);
    TEST_ASSERT_EQUAL_INT(1, found_application);
    TEST_ASSERT_EQUAL_INT(1, found_apply);

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

void test_fst_prefix_enumerate_no_match() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);

    fst_builder_insert(builder, "apple", 0);
    fst_builder_insert(builder, "banana", 1);

    fst* f = fst_builder_finish(builder);

    char* terms[10];
    uint32_t ordinals[10];
    prefix_enum_ctx ctx = { terms, ordinals, 0, 10 };

    // Enumerate with non-existent prefix
    int count = fst_prefix_enumerate(f, "orange", prefix_callback, &ctx);

    TEST_ASSERT_EQUAL_INT(0, count);
    TEST_ASSERT_EQUAL_INT(0, ctx.count);

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

void test_fst_prefix_enumerate_all() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);

    fst_builder_insert(builder, "a", 0);
    fst_builder_insert(builder, "b", 1);
    fst_builder_insert(builder, "c", 2);

    fst* f = fst_builder_finish(builder);

    char* terms[10];
    uint32_t ordinals[10];
    prefix_enum_ctx ctx = { terms, ordinals, 0, 10 };

    // Empty prefix = enumerate all
    int count = fst_prefix_enumerate(f, "", prefix_callback, &ctx);

    TEST_ASSERT_EQUAL_INT(3, count);

    for (int i = 0; i < ctx.count; i++) {
        free(ctx.terms[i]);
    }

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}

void test_fst_size_bytes() {
    allocator* alloc = allocator_create_std();
    fst_builder* builder = fst_builder_create(alloc);

    fst_builder_insert(builder, "hello", 0);
    fst_builder_insert(builder, "world", 1);

    fst* f = fst_builder_finish(builder);

    size_t size = fst_size_bytes(f);
    TEST_ASSERT_TRUE(size > 0);

    fst_destroy(f);
    fst_builder_destroy(builder);
    allocator_destroy(alloc);
}


void run_all_tests_fst() {
    RUN_TEST(test_fst_builder_create);
    RUN_TEST(test_fst_single_term);
    RUN_TEST(test_fst_multiple_terms);
    RUN_TEST(test_fst_lookup_not_found);
    RUN_TEST(test_fst_shared_prefix);
    RUN_TEST(test_fst_prefix_enumerate);
    RUN_TEST(test_fst_prefix_enumerate_no_match);
    RUN_TEST(test_fst_prefix_enumerate_all);
    RUN_TEST(test_fst_size_bytes);
}

int main(void) {
    UNITY_BEGIN();
    run_all_tests_fst();
    return UNITY_END();
}

void setUp(void) {
    // empty to satisfy compiler
}

void tearDown(void) {
    // empty to satisfy compiler
}
