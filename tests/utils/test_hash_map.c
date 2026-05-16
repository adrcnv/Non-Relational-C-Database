#include "../../include/unity/src/unity.h"
#include "../../src/utils/utils.h"
#include "../../src/memory alloc/memory_alloc.h"

// ============================================================================
// hash_m_std tests
// ============================================================================

void test_hash_m_std_create() {
    hash_m_std* map = hash_m_std_create(10);
    TEST_ASSERT_NOT_NULL(map);
    TEST_ASSERT_EQUAL_INT(10, map->size);
    hash_m_std_free_shallow(map);
}

void test_hash_m_std_insert_and_get() {
    hash_m_std* map = hash_m_std_create(16);

    int result = hash_m_std_insert(map, "hello", "world");
    TEST_ASSERT_EQUAL_INT(1, result);

    char* val = (char*)hash_m_std_get(map, "hello");
    TEST_ASSERT_NOT_NULL(val);
    TEST_ASSERT_EQUAL_STRING("world", val);

    hash_m_std_free_shallow(map);
}

void test_hash_m_std_get_missing_key() {
    hash_m_std* map = hash_m_std_create(16);

    char* val = (char*)hash_m_std_get(map, "nonexistent");
    TEST_ASSERT_NULL(val);

    hash_m_std_free_shallow(map);
}

void test_hash_m_std_multiple_entries() {
    hash_m_std* map = hash_m_std_create(16);

    hash_m_std_insert(map, "alpha", "first");
    hash_m_std_insert(map, "beta", "second");
    hash_m_std_insert(map, "gamma", "third");

    TEST_ASSERT_EQUAL_STRING("first", (char*)hash_m_std_get(map, "alpha"));
    TEST_ASSERT_EQUAL_STRING("second", (char*)hash_m_std_get(map, "beta"));
    TEST_ASSERT_EQUAL_STRING("third", (char*)hash_m_std_get(map, "gamma"));

    hash_m_std_free_shallow(map);
}

void test_hash_m_std_collision() {
    // With size 2: "gamma"(hash%2=0) and "ab"(hash%2=0) collide in bucket 0
    // They have DIFFERENT hashes so get() should distinguish them
    hash_m_std* map = hash_m_std_create(2);

    hash_m_std_insert(map, "gamma", "value_gamma");
    hash_m_std_insert(map, "ab", "value_ab");

    char* val_gamma = (char*)hash_m_std_get(map, "gamma");
    char* val_ab = (char*)hash_m_std_get(map, "ab");

    TEST_ASSERT_NOT_NULL(val_gamma);
    TEST_ASSERT_NOT_NULL(val_ab);
    TEST_ASSERT_EQUAL_STRING("value_gamma", val_gamma);
    TEST_ASSERT_EQUAL_STRING("value_ab", val_ab);

    hash_m_std_free_shallow(map);
}

void test_hash_m_std_collision_three_records() {
    // "gamma"(hash%2=0), "ab"(hash%2=0), "cd"(hash%2=0) all in bucket 0
    hash_m_std* map = hash_m_std_create(2);

    hash_m_std_insert(map, "gamma", "val1");
    hash_m_std_insert(map, "ab", "val2");
    hash_m_std_insert(map, "cd", "val3");

    TEST_ASSERT_EQUAL_STRING("val1", (char*)hash_m_std_get(map, "gamma"));
    TEST_ASSERT_EQUAL_STRING("val2", (char*)hash_m_std_get(map, "ab"));
    TEST_ASSERT_EQUAL_STRING("val3", (char*)hash_m_std_get(map, "cd"));

    hash_m_std_free_shallow(map);
}

void test_hash_m_std_free_deep_with_destructor() {
    hash_m_std* map = hash_m_std_create(16);

    // Insert heap-allocated values
    char* v1 = malloc(16);
    char* v2 = malloc(16);
    strcpy(v1, "heap_val_1");
    strcpy(v2, "heap_val_2");

    hash_m_std_insert(map, "key1", v1);
    hash_m_std_insert(map, "key2", v2);

    // free_deep with NULL destructor should call free() on each datum
    hash_m_std_free_deep(map, NULL);
    // If this doesn't crash, the free worked correctly
}

// ============================================================================
// hash_m_arena tests
// ============================================================================

void test_hash_m_arena_create() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    hash_m_arena* map = hash_m_arena_create(10, alloc);
    TEST_ASSERT_NOT_NULL(map);
    TEST_ASSERT_EQUAL_INT(10, map->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_hash_m_arena_insert_and_get() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    hash_m_arena* map = hash_m_arena_create(16, alloc);

    int result = hash_m_arena_insert(map, "hello", "world");
    TEST_ASSERT_EQUAL_INT(1, result);

    char* val = (char*)hash_m_arena_get(map, "hello");
    TEST_ASSERT_NOT_NULL(val);
    TEST_ASSERT_EQUAL_STRING("world", val);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_hash_m_arena_get_missing_key() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    hash_m_arena* map = hash_m_arena_create(16, alloc);

    char* val = (char*)hash_m_arena_get(map, "nonexistent");
    TEST_ASSERT_NULL(val);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_hash_m_arena_multiple_entries() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    hash_m_arena* map = hash_m_arena_create(16, alloc);

    hash_m_arena_insert(map, "alpha", "first");
    hash_m_arena_insert(map, "beta", "second");
    hash_m_arena_insert(map, "gamma", "third");

    TEST_ASSERT_EQUAL_STRING("first", (char*)hash_m_arena_get(map, "alpha"));
    TEST_ASSERT_EQUAL_STRING("second", (char*)hash_m_arena_get(map, "beta"));
    TEST_ASSERT_EQUAL_STRING("third", (char*)hash_m_arena_get(map, "gamma"));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_hash_m_arena_collision() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    // Size 2: "gamma" and "ab" both hash to bucket 0
    hash_m_arena* map = hash_m_arena_create(2, alloc);

    hash_m_arena_insert(map, "gamma", "value_gamma");
    hash_m_arena_insert(map, "ab", "value_ab");

    char* val_gamma = (char*)hash_m_arena_get(map, "gamma");
    char* val_ab = (char*)hash_m_arena_get(map, "ab");

    TEST_ASSERT_NOT_NULL(val_gamma);
    TEST_ASSERT_NOT_NULL(val_ab);
    TEST_ASSERT_EQUAL_STRING("value_gamma", val_gamma);
    TEST_ASSERT_EQUAL_STRING("value_ab", val_ab);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_hash_m_arena_collision_three_records() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    hash_m_arena* map = hash_m_arena_create(2, alloc);

    hash_m_arena_insert(map, "gamma", "val1");
    hash_m_arena_insert(map, "ab", "val2");
    hash_m_arena_insert(map, "cd", "val3");

    TEST_ASSERT_EQUAL_STRING("val1", (char*)hash_m_arena_get(map, "gamma"));
    TEST_ASSERT_EQUAL_STRING("val2", (char*)hash_m_arena_get(map, "ab"));
    TEST_ASSERT_EQUAL_STRING("val3", (char*)hash_m_arena_get(map, "cd"));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

// ============================================================================
// Test runner
// ============================================================================

void run_all_tests_hash_m() {
    // hash_m_std tests
    RUN_TEST(test_hash_m_std_create);
    RUN_TEST(test_hash_m_std_insert_and_get);
    RUN_TEST(test_hash_m_std_get_missing_key);
    RUN_TEST(test_hash_m_std_multiple_entries);
    RUN_TEST(test_hash_m_std_collision);
    RUN_TEST(test_hash_m_std_collision_three_records);
    RUN_TEST(test_hash_m_std_free_deep_with_destructor);

    // hash_m_arena tests
    RUN_TEST(test_hash_m_arena_create);
    RUN_TEST(test_hash_m_arena_insert_and_get);
    RUN_TEST(test_hash_m_arena_get_missing_key);
    RUN_TEST(test_hash_m_arena_multiple_entries);
    RUN_TEST(test_hash_m_arena_collision);
    RUN_TEST(test_hash_m_arena_collision_three_records);
}

int main(void) {
    UNITY_BEGIN();
    run_all_tests_hash_m();
    return UNITY_END();
}

void setUp(void) {
    // empty
}

void tearDown(void) {
    // empty
}
