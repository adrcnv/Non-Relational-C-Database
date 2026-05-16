#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../include/unity/src/unity.h"
#include "../../../src/input/filter/lowercase_filter.h"
#include "../../../src/input/tokenize/tokenizer.h"
#include "../../../src/memory alloc/allocator.h"
#include "../../../src/memory alloc/memory_alloc.h"

static mem_alloc_manager* mem;
static allocator* alloc;

void setUp(void) {
    mem = mem_alloc_manager_construct();
    TEST_ASSERT_NOT_NULL_MESSAGE(mem, "mem_alloc_manager_construct returned NULL");
    alloc = allocator_create_arena(mem);
    TEST_ASSERT_NOT_NULL_MESSAGE(alloc, "allocator_create_arena returned NULL");
}

void tearDown(void) {
    if (alloc) { allocator_destroy(alloc); alloc = NULL; }
    if (mem) { mem_alloc_manager_destroy(mem); mem = NULL; }
}

static token* make_token(const char* text, uint32_t pos_delta) {
    token* t = ALLOC(alloc, sizeof(token));
    TEST_ASSERT_NOT_NULL_MESSAGE(t, "token allocation failed");
    uint32_t len = (uint32_t)strlen(text);
    char* buf = ALLOC(alloc, len + 1);
    TEST_ASSERT_NOT_NULL_MESSAGE(buf, "token text allocation failed");
    memcpy(buf, text, len + 1);
    t->text.string = buf;
    t->text.len = len;
    t->pos_delta = pos_delta;
    t->start = 0;
    return t;
}

static vec_arena* make_tokens(const char* texts[], uint32_t count) {
    vec_arena* tokens = vec_arena_create((int32_t)count, alloc);
    TEST_ASSERT_NOT_NULL_MESSAGE(tokens, "vec_arena_create returned NULL");
    for (uint32_t i = 0; i < count; i++) {
        vec_arena_append(tokens, make_token(texts[i], 1));
    }
    return tokens;
}

// ============================================================================
// Tests
// ============================================================================

void test_lowercase_ascii(void) {
    const char* texts[] = { "Hello", "WORLD", "FoO" };
    vec_arena* tokens = make_tokens(texts, 3);

    vec_arena* result = lowercase_filter(tokens, alloc);
    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_INT32(3, result->size);

    token* t0 = vec_arena_get(result, 0);
    token* t1 = vec_arena_get(result, 1);
    token* t2 = vec_arena_get(result, 2);

    TEST_ASSERT_EQUAL_STRING("hello", t0->text.string);
    TEST_ASSERT_EQUAL_UINT32(5, t0->text.len);
    TEST_ASSERT_EQUAL_STRING("world", t1->text.string);
    TEST_ASSERT_EQUAL_UINT32(5, t1->text.len);
    TEST_ASSERT_EQUAL_STRING("foo", t2->text.string);
    TEST_ASSERT_EQUAL_UINT32(3, t2->text.len);
}

void test_lowercase_already_lower(void) {
    const char* texts[] = { "hello", "world" };
    vec_arena* tokens = make_tokens(texts, 2);

    token* t0_before = vec_arena_get(tokens, 0);
    const char* ptr_before = t0_before->text.string;

    vec_arena* result = lowercase_filter(tokens, alloc);
    TEST_ASSERT_NOT_NULL(result);

    // Already lowercase — should not allocate new arena memory
    token* t0_after = vec_arena_get(result, 0);
    TEST_ASSERT_EQUAL_PTR(ptr_before, t0_after->text.string);
}

void test_lowercase_preserves_position(void) {
    const char* texts[] = { "ABC" };
    vec_arena* tokens = make_tokens(texts, 1);

    token* t = vec_arena_get(tokens, 0);
    t->pos_delta = 3;
    t->start = 42;

    lowercase_filter(tokens, alloc);

    t = vec_arena_get(tokens, 0);
    TEST_ASSERT_EQUAL_STRING("abc", t->text.string);
    TEST_ASSERT_EQUAL_UINT32(3, t->pos_delta);
    TEST_ASSERT_EQUAL_UINT32(42, t->start);
}

void test_lowercase_empty_tokens(void) {
    vec_arena* tokens = vec_arena_create(4, alloc);
    vec_arena* result = lowercase_filter(tokens, alloc);
    TEST_ASSERT_NOT_NULL(result);
    TEST_ASSERT_EQUAL_INT32(0, result->size);
}

void test_lowercase_null_returns_null(void) {
    TEST_ASSERT_NULL(lowercase_filter(NULL, alloc));
}

void test_lowercase_unicode_casefold(void) {
    // German sharp s: casefolding maps ß → ss
    const char* texts[] = { "Stra\xc3\x9f" "e" }; // "Straße" in UTF-8
    vec_arena* tokens = make_tokens(texts, 1);

    lowercase_filter(tokens, alloc);

    token* t = vec_arena_get(tokens, 0);
    TEST_ASSERT_EQUAL_STRING("strasse", t->text.string);
    TEST_ASSERT_EQUAL_UINT32(7, t->text.len);
}

void test_lowercase_mixed_ascii_unicode(void) {
    const char* texts[] = { "Hello", "\xc3\x9c" }; // "Hello", "Ü"
    vec_arena* tokens = make_tokens(texts, 2);

    lowercase_filter(tokens, alloc);

    token* t0 = vec_arena_get(tokens, 0);
    token* t1 = vec_arena_get(tokens, 1);

    TEST_ASSERT_EQUAL_STRING("hello", t0->text.string);
    TEST_ASSERT_EQUAL_STRING("\xc3\xbc", t1->text.string); // "ü"
    TEST_ASSERT_EQUAL_UINT32(2, t1->text.len);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_lowercase_ascii);
    RUN_TEST(test_lowercase_already_lower);
    RUN_TEST(test_lowercase_preserves_position);
    RUN_TEST(test_lowercase_empty_tokens);
    RUN_TEST(test_lowercase_null_returns_null);
    RUN_TEST(test_lowercase_unicode_casefold);
    RUN_TEST(test_lowercase_mixed_ascii_unicode);
    return UNITY_END();
}
