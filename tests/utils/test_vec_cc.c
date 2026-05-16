#include "../../include/unity/src/unity.h"
#include "../../src/utils/utils.h"

// cache coherent vector tests, largely the same as vanilla vector, will note down the differences where applicable

void test_vec_cc_create() {
    vec_cc_std* vector = vec_cc_std_create(3, sizeof(int));
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(3, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);
    TEST_ASSERT_EQUAL_size_t(vector->element_size, sizeof(int));
    vec_cc_std_free(vector);
}


void test_vec_cc_append() {
    vec_cc_std* vector = vec_cc_std_create(3, sizeof(int));
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(3, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);
    TEST_ASSERT_EQUAL_size_t(vector->element_size, sizeof(int));

    int firstElement = 1337;
    int secondElement = 1456;

    vec_cc_std_append(vector, &firstElement);
    vec_cc_std_append(vector, &secondElement);
    // we've inserted two elements without resizing
    TEST_ASSERT_EQUAL_INT(3, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(2, vector->size);

    int* extractedFirstElement = vec_cc_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(*extractedFirstElement, 1337);
    // we're copying elements into collection, and are therefore creating a copy
    TEST_ASSERT_NOT_EQUAL(extractedFirstElement, &firstElement);

    int* extractedSecondElement = vec_cc_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(*extractedSecondElement, 1456);
    // we're copying elements into collection, and are therefore creating a copy
    TEST_ASSERT_NOT_EQUAL(extractedSecondElement, &secondElement);

    vec_cc_std_free(vector);
}

void test_vec_cc_append_resize(){
    vec_cc_std* vector = vec_cc_std_create(2, sizeof(int));
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(2, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int firstElement = 1337;
    int secondElement = 1456;
    int thirdElement = 1526;

    // pull out innards of vector to see if it gets resized
    void* pre_resize_records = vector->records;

    vec_cc_std_append(vector, &firstElement);
    vec_cc_std_append(vector, &secondElement);

    //resize happens here
    vec_cc_std_append(vector, &thirdElement);

    // 2 * 3 / 2 on integers equals 3, then + 2 = 5
    TEST_ASSERT_EQUAL_INT(5, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);
    //the actual pointer to array of records should not be the same
    TEST_ASSERT_NOT_EQUAL(pre_resize_records, vector->records);

    // values are preserved after resize (copied into new block)
    int* post_resize_first_record = vec_cc_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(firstElement, *post_resize_first_record);

    int* post_resize_second_record = vec_cc_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(secondElement, *post_resize_second_record);

    vec_cc_std_free(vector);
}

//using insert function as if it was append
void test_vec_cc_insert_appending(){
    vec_cc_std* vector = vec_cc_std_create(4, sizeof(int));
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(4, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int firstElement = 1337;
    int secondElement = 1456;
    int thirdElement = 1526;

    vec_cc_std_insert(vector, 0, &firstElement);
    vec_cc_std_insert(vector, 1, &secondElement);
    vec_cc_std_insert(vector, 2, &thirdElement);

    TEST_ASSERT_EQUAL_INT(4, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);

    int* extractedFirstElement = vec_cc_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(*extractedFirstElement, 1337);
    TEST_ASSERT_NOT_EQUAL(&firstElement, extractedFirstElement);

    int* extractedSecondElement = vec_cc_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(*extractedSecondElement, 1456);
    TEST_ASSERT_NOT_EQUAL(&secondElement, extractedSecondElement);

    int* extractedThirdElement = vec_cc_std_get(vector, 2);
    TEST_ASSERT_EQUAL_INT(*extractedThirdElement, 1526);
    TEST_ASSERT_NOT_EQUAL(&thirdElement, extractedThirdElement);

    vec_cc_std_free(vector);
}

void test_vec_cc_insert_into_middle(){
    vec_cc_std* vector = vec_cc_std_create(6, sizeof(int));
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(6, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int firstElement = 1337;
    int secondElement = 1456;
    int thirdElement = 1526;

    vec_cc_std_insert(vector, 0, &firstElement);
    vec_cc_std_insert(vector, 1, &secondElement);
    vec_cc_std_insert(vector, 2, &thirdElement);

    TEST_ASSERT_EQUAL_INT(6, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);

    int insertedElement = 282;

    vec_cc_std_insert(vector, 1, &insertedElement);

    TEST_ASSERT_EQUAL_INT(6, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(4, vector->size);

    int* extractedElement = vec_cc_std_get(vector, 1);
    int* extractedSecondElement = vec_cc_std_get(vector, 2);

    TEST_ASSERT_EQUAL_INT(*extractedElement, 282);
    TEST_ASSERT_NOT_EQUAL(&insertedElement, extractedElement);

    TEST_ASSERT_EQUAL_INT(*extractedSecondElement, 1456);
    TEST_ASSERT_NOT_EQUAL(&secondElement, extractedSecondElement);

    vec_cc_std_free(vector);
}

void test_vec_cc_insert_appending_resize(){
    vec_cc_std* vector = vec_cc_std_create(2, sizeof(int));
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(2, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int firstElement = 1;
    int secondElement = 2;
    int thirdElement = 3;

    // pull out innards of vector to see if it gets resized
    void* pre_resize_records = vector->records;

    vec_cc_std_insert(vector, 0, &firstElement);
    vec_cc_std_insert(vector, 1, &secondElement);

    //resize happens here
    vec_cc_std_insert(vector, 2, &thirdElement);

    // 2 * 3 / 2 on integers equals 3, then + 2 = 5
    TEST_ASSERT_EQUAL_INT(5, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);
    //the actual pointer to array of records should not be the same
    TEST_ASSERT_NOT_EQUAL(pre_resize_records, vector->records);

    // values are preserved after resize (copied into new block)
    int* post_resize_first_record = vec_cc_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(firstElement, *post_resize_first_record);

    int* post_resize_second_record = vec_cc_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(secondElement, *post_resize_second_record);

    vec_cc_std_free(vector);
}


void test_vec_cc_insert_into_middle_resize(){
    vec_cc_std* vector = vec_cc_std_create(2, sizeof(int));
    TEST_ASSERT_NOT_NULL(vector);
    TEST_ASSERT_EQUAL_INT(2, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(0, vector->size);

    int firstElement = 1;
    int secondElement = 2;
    int insertedElement = 3;

    // pull out innards of vector to see if it gets resized
    void* pre_resize_records = vector->records;

    vec_cc_std_insert(vector, 0, &firstElement);
    vec_cc_std_insert(vector, 1, &secondElement);

    //resize happens here
    vec_cc_std_insert(vector, 1, &insertedElement);

    // 2 * 3 / 2 on integers equals 3, then + 2 = 5
    TEST_ASSERT_EQUAL_INT(5, vector->allocated_size);
    TEST_ASSERT_EQUAL_INT(3, vector->size);
    //the actual pointer to array of records should not be the same
    TEST_ASSERT_NOT_EQUAL(pre_resize_records, vector->records);

    // values are preserved after resize, with inserted element at correct position
    int* post_resize_first_record = vec_cc_std_get(vector, 0);
    TEST_ASSERT_EQUAL_INT(firstElement, *post_resize_first_record);

    int* post_resize_second_record = vec_cc_std_get(vector, 1);
    TEST_ASSERT_EQUAL_INT(insertedElement, *post_resize_second_record);

    int* post_resize_third_record = vec_cc_std_get(vector, 2);
    TEST_ASSERT_EQUAL_INT(secondElement, *post_resize_third_record);

    vec_cc_std_free(vector);
}

// Runs all tests in this file
void run_all_tests_vec_cc() {
    RUN_TEST(test_vec_cc_create);
    RUN_TEST(test_vec_cc_append);
    RUN_TEST(test_vec_cc_append_resize);
    RUN_TEST(test_vec_cc_insert_appending);
    RUN_TEST(test_vec_cc_insert_into_middle);
    RUN_TEST(test_vec_cc_insert_appending_resize);
    RUN_TEST(test_vec_cc_insert_into_middle_resize);
}

int main(void) {
    // Unity setup
    UNITY_BEGIN();
    run_all_tests_vec_cc();
    return UNITY_END();
}

void setUp(void) {
    // empty to satisfy compiler
}

void tearDown(void) {
    // empty to satisfy compiler
}
