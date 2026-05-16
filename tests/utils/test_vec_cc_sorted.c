#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../include/unity/src/unity.h"
#include "../../src/utils/utils.h"
#include "../../src/memory alloc/allocator.h"
#include "../../src/memory alloc/memory_alloc.h"

void setUp(void) {}
void tearDown(void) {}

// ============================================================================
// comparators
// ============================================================================

static int32_t cmp_int(const void* a, const void* b) {
    int32_t va = *(const int32_t*)a;
    int32_t vb = *(const int32_t*)b;
    if (va < vb) return -1;
    if (va > vb) return 1;
    return 0;
}

// fixed-size field entry for string comparator test
typedef struct {
    char path[64];
} field_entry;

static int32_t cmp_field_entry(const void* a, const void* b) {
    return (int32_t)strcmp(((const field_entry*)a)->path, ((const field_entry*)b)->path);
}

// ============================================================================
// sorted_insert tests
// ============================================================================

void test_sorted_insert_ascending() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(4, sizeof(int32_t), alloc);

    int32_t vals[] = {10, 30, 20, 5};
    for (int i = 0; i < 4; i++) {
        int result = vec_cc_arena_sorted_insert(vec, &vals[i], cmp_int);
        TEST_ASSERT_EQUAL_INT(1, result);
    }

    TEST_ASSERT_EQUAL_INT(4, vec->size);
    TEST_ASSERT_EQUAL_INT32(5,  *(int32_t*)vec_cc_arena_get(vec, 0));
    TEST_ASSERT_EQUAL_INT32(10, *(int32_t*)vec_cc_arena_get(vec, 1));
    TEST_ASSERT_EQUAL_INT32(20, *(int32_t*)vec_cc_arena_get(vec, 2));
    TEST_ASSERT_EQUAL_INT32(30, *(int32_t*)vec_cc_arena_get(vec, 3));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_sorted_insert_duplicate_rejected() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(4, sizeof(int32_t), alloc);

    int32_t a = 10, b = 20, c = 10;
    vec_cc_arena_sorted_insert(vec, &a, cmp_int);
    vec_cc_arena_sorted_insert(vec, &b, cmp_int);
    int result = vec_cc_arena_sorted_insert(vec, &c, cmp_int);

    TEST_ASSERT_TRUE(result < 0);
    TEST_ASSERT_EQUAL_INT(2, vec->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_sorted_insert_with_resize() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(2, sizeof(int32_t), alloc);

    int32_t vals[] = {50, 10, 40, 20, 30};
    for (int i = 0; i < 5; i++) {
        vec_cc_arena_sorted_insert(vec, &vals[i], cmp_int);
    }

    TEST_ASSERT_EQUAL_INT(5, vec->size);
    for (int32_t i = 0; i < 5; i++) {
        int32_t expected = (i + 1) * 10;
        TEST_ASSERT_EQUAL_INT32(expected, *(int32_t*)vec_cc_arena_get(vec, i));
    }

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

// ============================================================================
// bsearch tests
// ============================================================================

void test_bsearch_found() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(4, sizeof(int32_t), alloc);

    int32_t vals[] = {10, 20, 30, 40};
    for (int i = 0; i < 4; i++) {
        vec_cc_arena_sorted_insert(vec, &vals[i], cmp_int);
    }

    int32_t key = 30;
    int32_t* found = vec_cc_arena_bsearch(vec, &key, cmp_int);
    TEST_ASSERT_NOT_NULL(found);
    TEST_ASSERT_EQUAL_INT32(30, *found);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_bsearch_not_found() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(4, sizeof(int32_t), alloc);

    int32_t vals[] = {10, 20, 30};
    for (int i = 0; i < 3; i++) {
        vec_cc_arena_sorted_insert(vec, &vals[i], cmp_int);
    }

    int32_t key = 25;
    TEST_ASSERT_NULL(vec_cc_arena_bsearch(vec, &key, cmp_int));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_bsearch_empty() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(4, sizeof(int32_t), alloc);

    int32_t key = 10;
    TEST_ASSERT_NULL(vec_cc_arena_bsearch(vec, &key, cmp_int));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_bsearch_first_and_last() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(4, sizeof(int32_t), alloc);

    int32_t vals[] = {10, 20, 30, 40};
    for (int i = 0; i < 4; i++) {
        vec_cc_arena_sorted_insert(vec, &vals[i], cmp_int);
    }

    int32_t first = 10, last = 40;
    TEST_ASSERT_NOT_NULL(vec_cc_arena_bsearch(vec, &first, cmp_int));
    TEST_ASSERT_NOT_NULL(vec_cc_arena_bsearch(vec, &last, cmp_int));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

// ============================================================================
// field_entry tests (mirrors field dictionary use case)
// ============================================================================

void test_field_entry_sorted_insert_and_lookup() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_cc_arena* vec = vec_cc_arena_create(4, sizeof(field_entry), alloc);

    field_entry entries[] = {{"user.name"}, {"title"}, {"user.email"}, {"body"}};
    for (int i = 0; i < 4; i++) {
        vec_cc_arena_sorted_insert(vec, &entries[i], cmp_field_entry);
    }

    TEST_ASSERT_EQUAL_INT(4, vec->size);

    // should be sorted: body, title, user.email, user.name
    TEST_ASSERT_EQUAL_STRING("body",       ((field_entry*)vec_cc_arena_get(vec, 0))->path);
    TEST_ASSERT_EQUAL_STRING("title",      ((field_entry*)vec_cc_arena_get(vec, 1))->path);
    TEST_ASSERT_EQUAL_STRING("user.email", ((field_entry*)vec_cc_arena_get(vec, 2))->path);
    TEST_ASSERT_EQUAL_STRING("user.name",  ((field_entry*)vec_cc_arena_get(vec, 3))->path);

    // index = field_id: lookup "title" should be at index 1
    field_entry key = {"title"};
    field_entry* found = vec_cc_arena_bsearch(vec, &key, cmp_field_entry);
    TEST_ASSERT_NOT_NULL(found);
    TEST_ASSERT_EQUAL_STRING("title", found->path);

    // field_id = pointer arithmetic
    int32_t field_id = (int32_t)(((char*)found - (char*)vec->records) / vec->element_size);
    TEST_ASSERT_EQUAL_INT32(1, field_id);

    // duplicate rejected
    field_entry dup = {"body"};
    TEST_ASSERT_TRUE(vec_cc_arena_sorted_insert(vec, &dup, cmp_field_entry) < 0);
    TEST_ASSERT_EQUAL_INT(4, vec->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_sorted_insert_ascending);
    RUN_TEST(test_sorted_insert_duplicate_rejected);
    RUN_TEST(test_sorted_insert_with_resize);
    RUN_TEST(test_bsearch_found);
    RUN_TEST(test_bsearch_not_found);
    RUN_TEST(test_bsearch_empty);
    RUN_TEST(test_bsearch_first_and_last);
    RUN_TEST(test_field_entry_sorted_insert_and_lookup);
    return UNITY_END();
}
