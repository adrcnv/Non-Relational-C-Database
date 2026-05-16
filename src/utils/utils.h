#ifndef UTILS_H
#define UTILS_H

#include "../memory alloc/allocator.h"

// remove this later
typedef struct doc_id_pos doc_id_pos;
struct doc_id_pos {
    unsigned long doc_id;
    int* positions;
};
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>

// destructor callback for nested allocations
typedef void (*destructor_fn)(void*);

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// str — internal string type. Once a string enters the innards (past raw layers
// like cJSON or utf8 validation), it should travel as str, not char* + len.
//
// INVARIANT: `string` is ALWAYS null-terminated. `len` excludes the terminator.
// The length is carried for O(1) length queries, length-prefixed serialization,
// and to avoid strlen() on hot paths — but the null terminator is still there
// so str can feed anything that walks until '\0' (FST, strcmp, printf %s).
// If you construct an str, you must copy len+1 bytes and write '\0' at [len].
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct str str;
struct str{
    uint32_t len;
    const char* string;
};

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct hash_m_record hash_m_record;
struct hash_m_record {
    void* datum;
    uint32_t key;
    hash_m_record* next;
};

typedef struct hash_m_arena hash_m_arena;
struct hash_m_arena {
    uint32_t size;
    hash_m_record** buckets;
    allocator* alloc;
};

typedef struct hash_m_std hash_m_std;
struct hash_m_std {
    uint32_t size;
    hash_m_record** buckets;
};

// Linked List Structure
typedef struct ll_node ll_node;
struct ll_node {
    ll_node* next;
    void* datum;
};

typedef struct llist llist;
struct llist {
    ll_node* head;
    int size;
    allocator* alloc;
};

typedef struct slist_node slist_node;
struct slist_node {
    void* datum;
    slist_node** next;
};

typedef struct slist slist;
struct slist {
    int max_level;
    int current_level;
    slist_node* head;
    allocator* alloc;
};

// Hash Map Functions
uint32_t str_hash(const char* string); //hashing function, internal

hash_m_arena* hash_m_arena_create(uint32_t size, allocator* alloc); //hash map constructor
int hash_m_arena_insert(hash_m_arena* hash_map, const char* key, void* val); //insert function
void* hash_m_arena_get(hash_m_arena* hash_map, const char* key); //get function, will return NULL if no record is inside, doubles as "exists?" fucntion

hash_m_record* hash_m_add_to_bucket(hash_m_record* head_record, hash_m_record* new_record); //internal, do not use

hash_m_std* hash_m_std_create(uint32_t size); //hash map constructor
int hash_m_std_insert(hash_m_std* hash_map, const char* key, void* val); //insert function
void* hash_m_std_get(hash_m_std* hash_map, const char* key); //get function, will return NULL if no record is inside, doubles as "exists?" fucntion

void hash_m_std_free_shallow(hash_m_std* hash_map); //destroys hash map but DOES NOT touch data it points to
void hash_m_std_free_deep(hash_m_std* hash_map, destructor_fn destructor_element); //destroys hash map but DOES touch data it points to

///////////////////////////////////////////////////////////////////////////////////////////////////////////

// VECTOR HEADER FUNCTIONS AND DATA


///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_std: Standard heap-allocated vector of pointers
// - Uses malloc/free
// - Caller must call free functions to clean up
// - Resize frees old buffer
///////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct vec_std vec_std;
struct vec_std {
    int32_t size;
    int32_t allocated_size;
    void** records;
};

vec_std* vec_std_create(int32_t size);
int32_t vec_std_insert(vec_std* vector, int32_t index, void* insert_record);
int32_t vec_std_append(vec_std* vector, void* insert_record);
void* vec_std_get(vec_std* vector, int32_t index);
int32_t vec_std_delete(vec_std* vector, int32_t index);
void* vec_std_pop(vec_std* vector);
int32_t vec_std_delete_deep(vec_std* vector, int32_t index, destructor_fn destructor);
void vec_std_free_shallow(vec_std* vector);
void vec_std_free_deep(vec_std* vector, destructor_fn destructor);

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_arena: Arena-allocated vector of pointers
// - Uses provided arena allocator
// - NO free functions - arena handles cleanup
// - Resize allocates new buffer, old becomes dead memory (arena tradeoff)
///////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct vec_arena vec_arena;
struct vec_arena {
    int32_t size;
    int32_t allocated_size;
    void** records;
    allocator* alloc;
};

vec_arena* vec_arena_create(int32_t size, allocator* alloc);
int32_t vec_arena_insert(vec_arena* vector, int32_t index, void* insert_record);
int32_t vec_arena_append(vec_arena* vector, void* insert_record);
void* vec_arena_get(vec_arena* vector, int32_t index);
int32_t vec_arena_delete(vec_arena* vector, int32_t index);
int32_t vec_arena_modify(vec_arena* vector, int32_t index, void* inplace_record);
// NO free functions - arena owns this memory

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_cc_std: Standard heap-allocated cache-contiguous vector (inline data)
// - Uses malloc/free
// - Copies data into contiguous memory
// - Caller must call free function to clean up
///////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct vec_cc_std vec_cc_std;
struct vec_cc_std {
    int32_t size;
    int32_t allocated_size;
    void* records;
    size_t element_size;
};

vec_cc_std* vec_cc_std_create(int32_t size, size_t element_type_size);
int32_t vec_cc_std_insert(vec_cc_std* vector, int32_t index, void* insert_record);
int32_t vec_cc_std_append(vec_cc_std* vector, void* insert_record);
void* vec_cc_std_get(vec_cc_std* vector, int32_t index);
void vec_cc_std_free(vec_cc_std* vector);

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_cc_arena: Arena-allocated cache-coherent vector (inline data)
// - Uses provided arena allocator
// - Copies data into contiguous memory
// - NO free function - arena handles cleanup
///////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct vec_cc_arena vec_cc_arena;
struct vec_cc_arena {
    int32_t size;
    int32_t allocated_size;
    void* records;
    size_t element_size;
    allocator* alloc;
};

vec_cc_arena* vec_cc_arena_create(int32_t size, size_t element_type_size, allocator* alloc);
int32_t vec_cc_arena_insert(vec_cc_arena* vector, int32_t index, void* insert_record);
int32_t vec_cc_arena_append(vec_cc_arena* vector, void* insert_record);
void* vec_cc_arena_get(vec_cc_arena* vector, int32_t index);
int32_t vec_cc_arena_sorted_insert(vec_cc_arena* vector, void* element, int32_t (*cmp)(const void*, const void*));
void* vec_cc_arena_bsearch(vec_cc_arena* vector, const void* key, int32_t (*cmp)(const void*, const void*));
// NO free function - arena owns this memory

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_std_iterator: Iterator for vec_std
///////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct vec_std_iterator vec_std_iterator;
struct vec_std_iterator {
    int32_t curr_index;
    vec_std* vector;
};

vec_std_iterator* vec_std_iterator_create(vec_std* vector);
bool vec_std_iterator_has_next(vec_std_iterator* iterator);
void* vec_std_iterator_iterate(vec_std_iterator* iterator);
void vec_std_iterator_destroy(vec_std_iterator* iterator);


///////////////////////////////////////////////////////////////////////////////////////////////////////////

// Linked List Functions
llist* llist_create(allocator* alloc);
int llist_insert(llist* llist, void* datum, int pos);
void* llist_get(llist* llist, int pos);
void llist_free(llist* llist);

// Skip List Functions (Add if implemented)
// shallow data structure
slist* skip_list_create(int max_level, allocator* alloc);
int skip_list_insert(slist* slist, void* inserted_datum, bool (*slist_order_func)(void*, void*));
int skip_list_get(slist* slist, vec_std* result);
void skip_list_free_result(vec_std* result);
int skip_list_insert_doc_id_pos(slist* slist, doc_id_pos* inserted_datum);
bool skip_list_order_doc_id(void* inserted_datum, void* current);

///////////////////////////////////////////////////////////////////////////////////////////////////////////

// Growable byte buffer
typedef struct buffer buffer;
struct buffer {
    uint8_t* data;
    size_t size;        // current used size
    size_t capacity;    // allocated capacity
    allocator* alloc;
};

buffer* buffer_create(size_t initial_capacity, allocator* alloc);
int buffer_append(buffer* buf, const void* data, size_t len);
void buffer_destroy(buffer* buf);

// Growable byte buffer (malloc-backed, no allocator)
typedef struct buffer_std buffer_std;
struct buffer_std {
    uint8_t* data;
    size_t size;
    size_t capacity;
};

buffer_std* buffer_std_create(size_t initial_capacity);
int buffer_std_append(buffer_std* buf, const void* data, size_t len);
void buffer_std_free(buffer_std* buf);

#endif
