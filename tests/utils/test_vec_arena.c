#include <stdio.h>
#include <stdlib.h>
#include "../../include/unity/src/unity.h"
#include "../../src/utils/utils.h"
#include "../../src/memory alloc/allocator.h"
#include "../../src/memory alloc/memory_alloc.h"

void setUp(void) {}
void tearDown(void) {}

// ============================================================================
// vec_arena_delete tests
// ============================================================================

void test_vec_arena_delete_only_element() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1;
    vec_arena_append(v, &a);
    TEST_ASSERT_EQUAL_INT(1, v->size);

    int result = vec_arena_delete(v, 0);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_INT(0, v->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_delete_first() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, b = 2, c = 3;
    vec_arena_append(v, &a);
    vec_arena_append(v, &b);
    vec_arena_append(v, &c);

    int result = vec_arena_delete(v, 0);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_INT(2, v->size);
    TEST_ASSERT_EQUAL_PTR(&b, vec_arena_get(v, 0));
    TEST_ASSERT_EQUAL_PTR(&c, vec_arena_get(v, 1));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_delete_last() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, b = 2, c = 3;
    vec_arena_append(v, &a);
    vec_arena_append(v, &b);
    vec_arena_append(v, &c);

    int result = vec_arena_delete(v, 2);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_INT(2, v->size);
    TEST_ASSERT_EQUAL_PTR(&a, vec_arena_get(v, 0));
    TEST_ASSERT_EQUAL_PTR(&b, vec_arena_get(v, 1));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_delete_middle() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, b = 2, c = 3;
    vec_arena_append(v, &a);
    vec_arena_append(v, &b);
    vec_arena_append(v, &c);

    int result = vec_arena_delete(v, 1);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_INT(2, v->size);
    TEST_ASSERT_EQUAL_PTR(&a, vec_arena_get(v, 0));
    TEST_ASSERT_EQUAL_PTR(&c, vec_arena_get(v, 1));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_delete_out_of_bounds_high() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1;
    vec_arena_append(v, &a);

    int result = vec_arena_delete(v, 1);
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_EQUAL_INT(1, v->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_delete_out_of_bounds_negative() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1;
    vec_arena_append(v, &a);

    int result = vec_arena_delete(v, -1);
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_EQUAL_INT(1, v->size);

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_delete_then_append() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, b = 2, c = 3, d = 4;
    vec_arena_append(v, &a);
    vec_arena_append(v, &b);
    vec_arena_append(v, &c);

    vec_arena_delete(v, 1);
    TEST_ASSERT_EQUAL_INT(2, v->size);

    vec_arena_append(v, &d);
    TEST_ASSERT_EQUAL_INT(3, v->size);
    TEST_ASSERT_EQUAL_PTR(&a, vec_arena_get(v, 0));
    TEST_ASSERT_EQUAL_PTR(&c, vec_arena_get(v, 1));
    TEST_ASSERT_EQUAL_PTR(&d, vec_arena_get(v, 2));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

// ============================================================================
// vec_arena_modify tests
// ============================================================================

void test_vec_arena_modify_first() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, b = 2, replacement = 99;
    vec_arena_append(v, &a);
    vec_arena_append(v, &b);

    int result = vec_arena_modify(v, 0, &replacement);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_INT(2, v->size);
    TEST_ASSERT_EQUAL_PTR(&replacement, vec_arena_get(v, 0));
    TEST_ASSERT_EQUAL_PTR(&b, vec_arena_get(v, 1));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_modify_last() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, b = 2, replacement = 99;
    vec_arena_append(v, &a);
    vec_arena_append(v, &b);

    int result = vec_arena_modify(v, 1, &replacement);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_INT(2, v->size);
    TEST_ASSERT_EQUAL_PTR(&a, vec_arena_get(v, 0));
    TEST_ASSERT_EQUAL_PTR(&replacement, vec_arena_get(v, 1));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_modify_middle() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, b = 2, c = 3, replacement = 99;
    vec_arena_append(v, &a);
    vec_arena_append(v, &b);
    vec_arena_append(v, &c);

    int result = vec_arena_modify(v, 1, &replacement);
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_INT(3, v->size);
    TEST_ASSERT_EQUAL_PTR(&a, vec_arena_get(v, 0));
    TEST_ASSERT_EQUAL_PTR(&replacement, vec_arena_get(v, 1));
    TEST_ASSERT_EQUAL_PTR(&c, vec_arena_get(v, 2));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_modify_out_of_bounds_high() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, replacement = 99;
    vec_arena_append(v, &a);

    int result = vec_arena_modify(v, 1, &replacement);
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_EQUAL_PTR(&a, vec_arena_get(v, 0));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

void test_vec_arena_modify_out_of_bounds_negative() {
    mem_alloc_manager* mem = mem_alloc_manager_construct();
    allocator* alloc = allocator_create_arena(mem);

    vec_arena* v = vec_arena_create(4, alloc);
    int a = 1, replacement = 99;
    vec_arena_append(v, &a);

    int result = vec_arena_modify(v, -1, &replacement);
    TEST_ASSERT_EQUAL_INT(0, result);
    TEST_ASSERT_EQUAL_PTR(&a, vec_arena_get(v, 0));

    allocator_destroy(alloc);
    mem_alloc_manager_destroy(mem);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_vec_arena_delete_only_element);
    RUN_TEST(test_vec_arena_delete_first);
    RUN_TEST(test_vec_arena_delete_last);
    RUN_TEST(test_vec_arena_delete_middle);
    RUN_TEST(test_vec_arena_delete_out_of_bounds_high);
    RUN_TEST(test_vec_arena_delete_out_of_bounds_negative);
    RUN_TEST(test_vec_arena_delete_then_append);
    RUN_TEST(test_vec_arena_modify_first);
    RUN_TEST(test_vec_arena_modify_last);
    RUN_TEST(test_vec_arena_modify_middle);
    RUN_TEST(test_vec_arena_modify_out_of_bounds_high);
    RUN_TEST(test_vec_arena_modify_out_of_bounds_negative);
    return UNITY_END();
}
