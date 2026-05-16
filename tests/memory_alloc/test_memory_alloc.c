#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../include/unity/src/unity.h"
#include "../../src/memory alloc/memory_alloc.h"

// Use small pool size for testing overflow behavior
#define TEST_POOL_SIZE 64

// ============================================================================
// mem_allocator tests
// ============================================================================

void test_mem_allocator_construct() {
    mem_allocator* alloc = mem_allocator_construct_with_size(TEST_POOL_SIZE);
    TEST_ASSERT_NOT_NULL(alloc);
    TEST_ASSERT_NOT_NULL(alloc->memory_pool_ptr);
    TEST_ASSERT_EQUAL_PTR(alloc->memory_pool_ptr, alloc->current_ptr);
    TEST_ASSERT_EQUAL_INT(TEST_POOL_SIZE, alloc->pool_size);
    mem_allocator_destroy(alloc);
}

void test_mem_allocator_allocate_basic() {
    mem_allocator* alloc = mem_allocator_construct_with_size(TEST_POOL_SIZE);

    void* ptr = mem_allocator_allocate(alloc, 16);
    TEST_ASSERT_NOT_NULL(ptr);
    TEST_ASSERT_EQUAL_PTR(alloc->memory_pool_ptr, ptr);
    TEST_ASSERT_EQUAL_PTR(alloc->memory_pool_ptr + 16, alloc->current_ptr);

    mem_allocator_destroy(alloc);
}

void test_mem_allocator_allocate_sequential() {
    mem_allocator* alloc = mem_allocator_construct_with_size(TEST_POOL_SIZE);

    void* ptr1 = mem_allocator_allocate(alloc, 8);
    void* ptr2 = mem_allocator_allocate(alloc, 8);
    void* ptr3 = mem_allocator_allocate(alloc, 8);

    TEST_ASSERT_NOT_NULL(ptr1);
    TEST_ASSERT_NOT_NULL(ptr2);
    TEST_ASSERT_NOT_NULL(ptr3);

    // Allocations should be contiguous
    TEST_ASSERT_EQUAL_PTR((uint8_t*)ptr1 + 8, ptr2);
    TEST_ASSERT_EQUAL_PTR((uint8_t*)ptr2 + 8, ptr3);

    mem_allocator_destroy(alloc);
}

void test_mem_allocator_allocate_exhausted() {
    mem_allocator* alloc = mem_allocator_construct_with_size(TEST_POOL_SIZE);

    // Allocate most of the pool
    void* ptr1 = mem_allocator_allocate(alloc, 60);
    TEST_ASSERT_NOT_NULL(ptr1);

    // This should fail - only 4 bytes left
    void* ptr2 = mem_allocator_allocate(alloc, 8);
    TEST_ASSERT_NULL(ptr2);

    // This should succeed - exactly 4 bytes left
    void* ptr3 = mem_allocator_allocate(alloc, 4);
    TEST_ASSERT_NOT_NULL(ptr3);

    // Now completely exhausted
    void* ptr4 = mem_allocator_allocate(alloc, 1);
    TEST_ASSERT_NULL(ptr4);

    mem_allocator_destroy(alloc);
}

void test_mem_allocator_reset() {
    mem_allocator* alloc = mem_allocator_construct_with_size(TEST_POOL_SIZE);

    // Allocate some memory
    void* ptr1 = mem_allocator_allocate(alloc, 32);
    TEST_ASSERT_NOT_NULL(ptr1);
    TEST_ASSERT_NOT_EQUAL(alloc->memory_pool_ptr, alloc->current_ptr);

    // Reset should move pointer back
    mem_allocator_reset(alloc);
    TEST_ASSERT_EQUAL_PTR(alloc->memory_pool_ptr, alloc->current_ptr);

    // Should be able to allocate again
    void* ptr2 = mem_allocator_allocate(alloc, 32);
    TEST_ASSERT_NOT_NULL(ptr2);
    TEST_ASSERT_EQUAL_PTR(ptr1, ptr2); // Same address as before

    mem_allocator_destroy(alloc);
}

void test_mem_allocator_reset_nil() {
    mem_allocator* alloc = mem_allocator_construct_with_size(TEST_POOL_SIZE);

    // Write some data
    uint8_t* ptr = mem_allocator_allocate(alloc, 16);
    memset(ptr, 0xAB, 16);
    TEST_ASSERT_EQUAL_UINT8(0xAB, ptr[0]);
    TEST_ASSERT_EQUAL_UINT8(0xAB, ptr[15]);

    // nil reset should zero memory
    mem_allocator_reset_nil(alloc);
    TEST_ASSERT_EQUAL_PTR(alloc->memory_pool_ptr, alloc->current_ptr);
    TEST_ASSERT_EQUAL_UINT8(0x00, alloc->memory_pool_ptr[0]);
    TEST_ASSERT_EQUAL_UINT8(0x00, alloc->memory_pool_ptr[15]);

    mem_allocator_destroy(alloc);
}

void test_mem_allocator_default_size() {
    mem_allocator* alloc = mem_allocator_construct();
    TEST_ASSERT_NOT_NULL(alloc);
    TEST_ASSERT_EQUAL_INT(DEFAULT_MEMORY_POOL_SIZE, alloc->pool_size);
    mem_allocator_destroy(alloc);
}

// ============================================================================
// mem_alloc_manager tests
// ============================================================================

void test_mem_alloc_manager_construct() {
    mem_alloc_manager* manager = mem_alloc_manager_construct_with_size(TEST_POOL_SIZE);
    TEST_ASSERT_NOT_NULL(manager);
    TEST_ASSERT_NOT_NULL(manager->memory_pools);
    TEST_ASSERT_EQUAL_INT(1, manager->memory_pools->size);
    TEST_ASSERT_EQUAL_INT(0, manager->current_memory_pool);
    TEST_ASSERT_EQUAL_INT(TEST_POOL_SIZE, manager->pool_size);
    mem_alloc_manager_destroy(manager);
}

void test_mem_alloc_manager_allocate_basic() {
    mem_alloc_manager* manager = mem_alloc_manager_construct_with_size(TEST_POOL_SIZE);

    void* ptr = mem_alloc_manager_allocate(manager, 16);
    TEST_ASSERT_NOT_NULL(ptr);

    mem_alloc_manager_destroy(manager);
}

void test_mem_alloc_manager_allocate_spawns_new_pool() {
    mem_alloc_manager* manager = mem_alloc_manager_construct_with_size(TEST_POOL_SIZE);

    // Should start with 1 pool
    TEST_ASSERT_EQUAL_INT(1, manager->memory_pools->size);
    TEST_ASSERT_EQUAL_INT(0, manager->current_memory_pool);

    // Exhaust first pool
    void* ptr1 = mem_alloc_manager_allocate(manager, 60);
    TEST_ASSERT_NOT_NULL(ptr1);

    // This allocation should trigger new pool creation
    void* ptr2 = mem_alloc_manager_allocate(manager, 32);
    TEST_ASSERT_NOT_NULL(ptr2);
    TEST_ASSERT_EQUAL_INT(2, manager->memory_pools->size);
    TEST_ASSERT_EQUAL_INT(1, manager->current_memory_pool);

    // Exhaust second pool
    void* ptr3 = mem_alloc_manager_allocate(manager, 30);
    TEST_ASSERT_NOT_NULL(ptr3);

    // Third pool
    void* ptr4 = mem_alloc_manager_allocate(manager, 16);
    TEST_ASSERT_NOT_NULL(ptr4);
    TEST_ASSERT_EQUAL_INT(3, manager->memory_pools->size);
    TEST_ASSERT_EQUAL_INT(2, manager->current_memory_pool);

    mem_alloc_manager_destroy(manager);
}

void test_mem_alloc_manager_allocate_too_large() {
    mem_alloc_manager* manager = mem_alloc_manager_construct_with_size(TEST_POOL_SIZE);

    // Allocation larger than pool size should fail
    void* ptr = mem_alloc_manager_allocate(manager, TEST_POOL_SIZE + 1);
    TEST_ASSERT_NULL(ptr);

    mem_alloc_manager_destroy(manager);
}

void test_mem_alloc_manager_reset() {
    mem_alloc_manager* manager = mem_alloc_manager_construct_with_size(TEST_POOL_SIZE);

    // Create multiple pools
    mem_alloc_manager_allocate(manager, 60);
    mem_alloc_manager_allocate(manager, 60);
    mem_alloc_manager_allocate(manager, 60);
    TEST_ASSERT_EQUAL_INT(3, manager->memory_pools->size);
    TEST_ASSERT_EQUAL_INT(2, manager->current_memory_pool);

    // Reset - pools should be reused, current_memory_pool back to 0
    mem_alloc_manager_reset(manager);
    TEST_ASSERT_EQUAL_INT(0, manager->current_memory_pool);

    // Allocate again - should work from first pool
    void* ptr = mem_alloc_manager_allocate(manager, 32);
    TEST_ASSERT_NOT_NULL(ptr);
    TEST_ASSERT_EQUAL_INT(0, manager->current_memory_pool);

    mem_alloc_manager_destroy(manager);
}

void test_mem_alloc_manager_reuses_pools_after_reset() {
    mem_alloc_manager* manager = mem_alloc_manager_construct_with_size(TEST_POOL_SIZE);

    // Fill up and create 2 pools
    mem_alloc_manager_allocate(manager, 60);
    mem_alloc_manager_allocate(manager, 60);
    TEST_ASSERT_EQUAL_INT(2, manager->memory_pools->size);

    // Reset
    mem_alloc_manager_reset(manager);

    // Fill up again - should reuse existing pools, not create new ones
    mem_alloc_manager_allocate(manager, 60);
    mem_alloc_manager_allocate(manager, 60);

    // Should still only have 2 pools (reused, not created new)
    TEST_ASSERT_EQUAL_INT(2, manager->memory_pools->size);

    mem_alloc_manager_destroy(manager);
}

void test_mem_alloc_manager_default_size() {
    mem_alloc_manager* manager = mem_alloc_manager_construct();
    TEST_ASSERT_NOT_NULL(manager);
    TEST_ASSERT_EQUAL_INT(DEFAULT_MEMORY_POOL_SIZE, manager->pool_size);
    mem_alloc_manager_destroy(manager);
}

// ============================================================================
// Test runner
// ============================================================================

void run_all_tests_memory_alloc() {
    // mem_allocator tests
    RUN_TEST(test_mem_allocator_construct);
    RUN_TEST(test_mem_allocator_allocate_basic);
    RUN_TEST(test_mem_allocator_allocate_sequential);
    RUN_TEST(test_mem_allocator_allocate_exhausted);
    RUN_TEST(test_mem_allocator_reset);
    RUN_TEST(test_mem_allocator_reset_nil);
    RUN_TEST(test_mem_allocator_default_size);

    // mem_alloc_manager tests
    RUN_TEST(test_mem_alloc_manager_construct);
    RUN_TEST(test_mem_alloc_manager_allocate_basic);
    RUN_TEST(test_mem_alloc_manager_allocate_spawns_new_pool);
    RUN_TEST(test_mem_alloc_manager_allocate_too_large);
    RUN_TEST(test_mem_alloc_manager_reset);
    RUN_TEST(test_mem_alloc_manager_reuses_pools_after_reset);
    RUN_TEST(test_mem_alloc_manager_default_size);
}

int main(void) {
    UNITY_BEGIN();
    run_all_tests_memory_alloc();
    return UNITY_END();
}

void setUp(void) {
    // empty
}

void tearDown(void) {
    // empty
}
