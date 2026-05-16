#include <stdio.h>
#include <stdlib.h>
#include "../../include/unity/src/unity.h"
#include "../../src/utils/utils.h"


void test_vec_std_create() {
    vec_std* vector = vec_std_create(3);
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(3, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);
    vec_std_free_deep(vector, NULL);
}

void test_vec_std_append(){
    vec_std* vector = vec_std_create(3);
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(3, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int* firstElement = malloc(sizeof(int));
    int* secondElement = malloc(sizeof(int));
    *firstElement = 150;
    *secondElement = 15;

    vec_std_append(vector, firstElement);
    vec_std_append(vector, secondElement);

    TEST_ASSERT_EQUAL_INT(3, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(2, vector->size);

    int* extractedFirstElement = vec_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(*firstElement, *extractedFirstElement);
    TEST_ASSERT_EQUAL_INT(150, *extractedFirstElement);
    TEST_ASSERT_EQUAL_PTR(firstElement, extractedFirstElement);

    int* extractedSecondElement = vec_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(*secondElement, *extractedSecondElement);
    TEST_ASSERT_EQUAL_INT(15, *extractedSecondElement);
    TEST_ASSERT_EQUAL_PTR(secondElement, extractedSecondElement);

    vec_std_free_deep(vector, NULL);
}

void test_vec_std_append_resize(){
    vec_std* vector = vec_std_create(2);
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(2, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int* firstElement = malloc(sizeof(int));
    int* secondElement = malloc(sizeof(int));
    int* thirdElement = malloc(sizeof(int));
    *firstElement = 1;
    *secondElement = 2;
    *thirdElement = 3;

    // pull out innards of vector to see if it gets resized
    void** pre_resize_records = vector->records;

    vec_std_append(vector, firstElement);
    vec_std_append(vector, secondElement);
    //resize happens here
    vec_std_append(vector, thirdElement);

    // 2 * 3 / 2 + 2 on integers equals 5
    TEST_ASSERT_EQUAL_INT(5, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);
    //the actual pointer to array of pointer should not be the same
    TEST_ASSERT_NOT_EQUAL(pre_resize_records, vector->records);

    //since we only hold pointers to allocated stuff, despite resizing,
    //the pointers themselves should still be equal
    int* extractedFirstElement = vec_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(*firstElement, *extractedFirstElement);
    TEST_ASSERT_EQUAL_INT(1, *extractedFirstElement);
    TEST_ASSERT_EQUAL_PTR(firstElement, extractedFirstElement);

    int* extractedSecondElement = vec_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(*secondElement, *extractedSecondElement);
    TEST_ASSERT_EQUAL_INT(2, *extractedSecondElement);
    TEST_ASSERT_EQUAL_PTR(secondElement, extractedSecondElement);

    int* extractedThirdElement = vec_std_get(vector, 2);
    TEST_ASSERT_EQUAL_INT(*thirdElement, *extractedThirdElement);
    TEST_ASSERT_EQUAL_INT(3, *extractedThirdElement);
    TEST_ASSERT_EQUAL_PTR(thirdElement, extractedThirdElement);

    vec_std_free_deep(vector, NULL);
}

void test_vec_std_insert_appending(){
    vec_std* vector = vec_std_create(4);
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(4, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int* firstElement = malloc(sizeof(int));
    int* secondElement = malloc(sizeof(int));
    int* thirdElement = malloc(sizeof(int));
    *firstElement = 1;
    *secondElement = 2;
    *thirdElement = 3;

    vec_std_insert(vector, 0, firstElement);
    vec_std_insert(vector, 1, secondElement);
    vec_std_insert(vector, 2, thirdElement);


    TEST_ASSERT_EQUAL_INT(4, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);

    int* extractedFirstElement = vec_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(*firstElement, *extractedFirstElement);
    TEST_ASSERT_EQUAL_INT(1, *extractedFirstElement);
    TEST_ASSERT_EQUAL_PTR(firstElement, extractedFirstElement);

    int* extractedSecondElement = vec_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(*secondElement, *extractedSecondElement);
    TEST_ASSERT_EQUAL_INT(2, *extractedSecondElement);
    TEST_ASSERT_EQUAL_PTR(secondElement, extractedSecondElement);

    int* extractedThirdElement = vec_std_get(vector, 2);
    TEST_ASSERT_EQUAL_INT(*thirdElement, *extractedThirdElement);
    TEST_ASSERT_EQUAL_INT(3, *extractedThirdElement);
    TEST_ASSERT_EQUAL_PTR(thirdElement, extractedThirdElement);

    vec_std_free_deep(vector, NULL);
}

void test_vec_std_insert_into_middle(){
    vec_std* vector = vec_std_create(6);
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(6, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int* firstElement = malloc(sizeof(int));
    int* secondElement = malloc(sizeof(int));
    int* thirdElement = malloc(sizeof(int));
    *firstElement = 1;
    *secondElement = 2;
    *thirdElement = 3;

    vec_std_insert(vector, 0, firstElement);
    vec_std_insert(vector, 1, secondElement);
    vec_std_insert(vector, 2, thirdElement);

    TEST_ASSERT_EQUAL_INT(6, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);

    int* insertedElement = malloc(sizeof(int));
    *insertedElement = 1337;

    vec_std_insert(vector, 1, insertedElement);

    TEST_ASSERT_EQUAL_INT(6, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(4, vector->size);

    int* extractedElement = vec_std_get(vector, 1);
    int* extractedSecondElement = vec_std_get(vector, 2);

    TEST_ASSERT_EQUAL_INT(*insertedElement, *extractedElement);
    TEST_ASSERT_EQUAL_INT(1337, *extractedElement);
    TEST_ASSERT_EQUAL_PTR(insertedElement, extractedElement);

    TEST_ASSERT_EQUAL_INT(*secondElement, *extractedSecondElement);
    TEST_ASSERT_EQUAL_INT(2, *extractedSecondElement);
    TEST_ASSERT_EQUAL_PTR(secondElement, extractedSecondElement);

    vec_std_free_deep(vector, NULL);
}

void test_vec_std_insert_appending_resize(){
    vec_std* vector = vec_std_create(2);
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(2, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int* firstElement = malloc(sizeof(int));
    int* secondElement = malloc(sizeof(int));
    int* thirdElement = malloc(sizeof(int));
    *firstElement = 1;
    *secondElement = 2;
    *thirdElement = 3;

    // pull out innards of vector to see if it gets resized
    void** pre_resize_records = vector->records;

    vec_std_insert(vector, 0, firstElement);
    vec_std_insert(vector, 1, secondElement);
    //resize happens here
    vec_std_insert(vector, 2, thirdElement);

    // 2 * 3 / 2 + 2 on integers equals 5
    TEST_ASSERT_EQUAL_INT(5, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);
    //the actual pointer to array of pointers should not be the same
    TEST_ASSERT_NOT_EQUAL(pre_resize_records, vector->records);

    //since we only hold pointers to allocated stuff, despite resizing,
    //the pointers themselves should still be equal
    int* extractedFirstElement = vec_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(*firstElement, *extractedFirstElement);
    TEST_ASSERT_EQUAL_INT(1, *extractedFirstElement);
    TEST_ASSERT_EQUAL_PTR(firstElement, extractedFirstElement);

    int* extractedSecondElement = vec_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(*secondElement, *extractedSecondElement);
    TEST_ASSERT_EQUAL_INT(2, *extractedSecondElement);
    TEST_ASSERT_EQUAL_PTR(secondElement, extractedSecondElement);

    int* extractedThirdElement = vec_std_get(vector, 2);
    TEST_ASSERT_EQUAL_INT(*thirdElement, *extractedThirdElement);
    TEST_ASSERT_EQUAL_INT(3, *extractedThirdElement);
    TEST_ASSERT_EQUAL_PTR(thirdElement, extractedThirdElement);

    vec_std_free_deep(vector, NULL);
}

void test_vec_std_insert_into_middle_resize(){
    vec_std* vector = vec_std_create(2);
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(2, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int* firstElement = malloc(sizeof(int));
    int* secondElement = malloc(sizeof(int));
    int* insertedElement = malloc(sizeof(int));
    *firstElement = 1;
    *secondElement = 2;
    *insertedElement = 1337;

    // pull out innards of vector to see if it gets resized
    void** pre_resize_records = vector->records;

    vec_std_insert(vector, 0, firstElement);
    vec_std_insert(vector, 1, secondElement);
    //resize happens here
    vec_std_insert(vector, 1, insertedElement);

    // 2 * 3 / 2 + 2 on integers equals 5
    TEST_ASSERT_EQUAL_INT(5, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);
    //the actual pointer to array of pointers should not be the same
    TEST_ASSERT_NOT_EQUAL(pre_resize_records, vector->records);

    //since we only hold pointers to allocated stuff, despite resizing,
    //the pointers themselves should still be equal
    int* extractedFirstElement = vec_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(*firstElement, *extractedFirstElement);
    TEST_ASSERT_EQUAL_INT(1, *extractedFirstElement);
    TEST_ASSERT_EQUAL_PTR(firstElement, extractedFirstElement);

    int* extractedElement = vec_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(*insertedElement, *extractedElement);
    TEST_ASSERT_EQUAL_INT(1337, *extractedElement);
    TEST_ASSERT_EQUAL_PTR(insertedElement, extractedElement);

    int* extractedSecondElement = vec_std_get(vector, 2);
    TEST_ASSERT_EQUAL_INT(*secondElement, *extractedSecondElement);
    TEST_ASSERT_EQUAL_INT(2, *extractedSecondElement);
    TEST_ASSERT_EQUAL_PTR(secondElement, extractedSecondElement);

    vec_std_free_deep(vector, NULL);
}


// Runs all tests in this file
void run_all_tests_vec() {
    RUN_TEST(test_vec_std_create);
    RUN_TEST(test_vec_std_append);
    RUN_TEST(test_vec_std_append_resize);
    RUN_TEST(test_vec_std_insert_appending);
    RUN_TEST(test_vec_std_insert_into_middle);
    RUN_TEST(test_vec_std_insert_appending_resize);
    RUN_TEST(test_vec_std_insert_into_middle_resize);
}

int main(void) {
    // Unity setup
    UNITY_BEGIN();
    run_all_tests_vec();  // Call your test runner
    return UNITY_END();
}

void setUp(void) {
    // empty to satisfy compiler
}

void tearDown(void) {
    // empty to satisfy compiler
}
