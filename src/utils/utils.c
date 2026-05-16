#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>


uint32_t str_hash(const char* string){
    uint32_t hash = 5381;
    uint32_t c;
    while (c = *string++){
        hash = ((hash << 5) + hash) + c;
    }

    return hash;
}

hash_m_record* hash_m_add_to_bucket(hash_m_record* head_record, hash_m_record* new_record){
    if (head_record == NULL){
        return new_record;
    }else{
        new_record->next = head_record;
        return new_record;
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// hash_m_arena: Arena-allocated hash map
///////////////////////////////////////////////////////////////////////////////////////////////////////////

hash_m_arena* hash_m_arena_create(uint32_t size, allocator* alloc){
    assert(size > 0 && "hash_m_arena_create: size must be > 0");
    assert(alloc != NULL && "hash_m_arena_create: NULL allocator");

    hash_m_arena* hash_map = (hash_m_arena*)ALLOC(alloc, sizeof(hash_m_arena));
    assert(hash_map != NULL && "hash_m_arena_create: allocation failed");
    hash_map->size = size;
    hash_map->alloc = alloc;
    hash_m_record** records = (hash_m_record**)ALLOC(alloc, sizeof(hash_m_record*) * size);
    assert(records != NULL && "hash_m_arena_create: allocation failed for buckets");

    memset(records, 0, sizeof(hash_m_record*) * size);
    hash_map->buckets = records;

    return hash_map;
}

int hash_m_arena_insert(hash_m_arena* hash_map, const char* key, void* val){
    assert(hash_map != NULL && "hash_m_arena_insert: NULL hash_map");
    assert(key != NULL && "hash_m_arena_insert: NULL key");
    uint32_t hashed_string = str_hash(key);
    uint32_t index = hashed_string % hash_map->size;
    hash_m_record* head_record = hash_map->buckets[index];

    hash_m_record* new_record = (hash_m_record*)ALLOC(hash_map->alloc, sizeof(hash_m_record));
    if (new_record == NULL){
        return 0;
    }
    new_record->datum = val;
    new_record->key = hashed_string;
    new_record->next = NULL;

    hash_map->buckets[index] = hash_m_add_to_bucket(head_record, new_record);

    return 1;
}

void* hash_m_arena_get(hash_m_arena* hash_map, const char* key){
    assert(hash_map != NULL && "hash_m_arena_get: NULL hash_map");
    assert(key != NULL && "hash_m_arena_get: NULL key");
    uint32_t hashed_string = str_hash(key);
    uint32_t index = hashed_string % hash_map->size;
    hash_m_record* record = hash_map->buckets[index];

    while(record != NULL){
        if(record->key == hashed_string){
            return record->datum;
        }
        record = record->next;
    }
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// hash_m_std: Standard heap-allocated hash map
///////////////////////////////////////////////////////////////////////////////////////////////////////////

hash_m_std* hash_m_std_create(uint32_t size){
    assert(size > 0 && "hash_m_std_create: size must be > 0");

    hash_m_std* hash_map = (hash_m_std*)malloc(sizeof(hash_m_std));
    assert(hash_map != NULL && "hash_m_std_create: malloc failed");
    hash_map->size = size;
    hash_m_record** records = (hash_m_record**)malloc(sizeof(hash_m_record*) * size);
    assert(records != NULL && "hash_m_std_create: malloc failed for buckets");

    memset(records, 0, sizeof(hash_m_record*) * size);
    hash_map->buckets = records;

    return hash_map;
}

int hash_m_std_insert(hash_m_std* hash_map, const char* key, void* val){
    assert(hash_map != NULL && "hash_m_std_insert: NULL hash_map");
    assert(key != NULL && "hash_m_std_insert: NULL key");
    uint32_t hashed_string = str_hash(key);
    uint32_t index = hashed_string % hash_map->size;
    hash_m_record* head_record = hash_map->buckets[index];

    hash_m_record* new_record = (hash_m_record*)malloc(sizeof(hash_m_record));
    if (new_record == NULL){
        return 0;
    }
    new_record->datum = val;
    new_record->key = hashed_string;
    new_record->next = NULL;

    hash_map->buckets[index] = hash_m_add_to_bucket(head_record, new_record);

    return 1;
}

void* hash_m_std_get(hash_m_std* hash_map, const char* key){
    assert(hash_map != NULL && "hash_m_std_get: NULL hash_map");
    assert(key != NULL && "hash_m_std_get: NULL key");
    uint32_t hashed_string = str_hash(key);
    uint32_t index = hashed_string % hash_map->size;
    hash_m_record* record = hash_map->buckets[index];

    while(record != NULL){
        if(record->key == hashed_string){
            return record->datum;
        }
        record = record->next;
    }
    return NULL;
}

void hash_m_std_free_shallow(hash_m_std* hash_map){
    for(uint32_t i = 0; i < hash_map->size; i++){
        hash_m_record* traverse_record = hash_map->buckets[i];
        while(traverse_record != NULL){
            hash_m_record* next_record = traverse_record->next;
            free(traverse_record);
            traverse_record = next_record;
        }
    }

    free(hash_map->buckets);
    free(hash_map);
}

void hash_m_std_free_deep(hash_m_std* hash_map, destructor_fn element_destructor){
    for(uint32_t i = 0; i < hash_map->size; i++){
        hash_m_record* traverse_record = hash_map->buckets[i];
        while(traverse_record != NULL){
            hash_m_record* next_record = traverse_record->next;
            if (element_destructor){
                element_destructor(traverse_record->datum);
            }else{
                free(traverse_record->datum);
            }
            free(traverse_record);
            traverse_record = next_record;
        }
    }

    free(hash_map->buckets);
    free(hash_map);
}



///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_std: Standard heap-allocated vector of pointers
///////////////////////////////////////////////////////////////////////////////////////////////////////////

vec_std* vec_std_create(int32_t size) {
    assert(size >= 1 && "vec_std_create: size must be >= 1");

    vec_std* vector = malloc(sizeof(vec_std));
    assert(vector != NULL && "vec_std_create: malloc failed");

    vector->size = 0;
    vector->allocated_size = size;

    void** records = malloc(sizeof(void*) * vector->allocated_size);
    assert(records != NULL && "vec_std_create: malloc failed for records");

    memset(records, 0, sizeof(void*) * vector->allocated_size);

    vector->records = records;
    return vector;
}

int32_t vec_std_insert(vec_std* vector, int32_t index, void* insert_record) {
    assert(vector != NULL && "vec_std_insert: NULL vector");
    assert(index >= 0 && index <= vector->size && "vec_std_insert: index out of bounds");

    void** records = vector->records;

    if (vector->size < vector->allocated_size) {
        memmove(&records[index + 1], &records[index], (vector->size - index) * sizeof(void*));
        records[index] = insert_record;
        vector->size++;
        return 1;
    } else {
        int32_t new_allocated_size = (vector->allocated_size * 3 / 2) + 2;
        void** new_records = malloc(sizeof(void*) * new_allocated_size);
        assert(new_records != NULL && "vec_std_insert: realloc failed");

        memcpy(new_records, vector->records, index * sizeof(void*));
        new_records[index] = insert_record;
        memcpy(&new_records[index + 1], &vector->records[index], (vector->size - index) * sizeof(void*));
        memset(&new_records[vector->size + 1], 0, (new_allocated_size - vector->size - 1) * sizeof(void*));

        free(vector->records);
        vector->records = new_records;
        vector->allocated_size = new_allocated_size;
        vector->size++;
        return 1;
    }

    return 0;
}

int32_t vec_std_append(vec_std* vector, void* insert_record) {
    assert(vector != NULL && "vec_std_append: NULL vector");

    if (vector->size < vector->allocated_size) {
        vector->records[vector->size] = insert_record;
        vector->size++;
        return 1;
    }

    int32_t new_allocated_size = (vector->allocated_size * 3 / 2) + 2;
    void** new_records = malloc(sizeof(void*) * new_allocated_size);
    assert(new_records != NULL && "vec_std_append: realloc failed");

    for (int32_t i = 0; i < vector->size; i++) {
        new_records[i] = vector->records[i];
    }
    new_records[vector->size] = insert_record;

    free(vector->records);
    vector->records = new_records;
    vector->allocated_size = new_allocated_size;
    vector->size++;

    return 1;
}

void* vec_std_get(vec_std* vector, int32_t index) {
    assert(vector != NULL && "vec_std_get: NULL vector");
    if (index < 0 || index >= vector->size) return NULL;
    return vector->records[index];
}

int32_t vec_std_delete(vec_std* vector, int32_t index) {
    assert(vector != NULL && "vec_std_delete: NULL vector");
    if (index < 0 || index >= vector->size) return 0;
    void** records = vector->records;
    memmove(&records[index], &records[index + 1], sizeof(void*) * (vector->size - index - 1));
    vector->size--;
    return 1;
}

void* vec_std_pop(vec_std* vector) {
    assert(vector != NULL && "vec_std_pop: NULL vector");
    if (vector->size == 0) return NULL;
    vector->size--;
    return vector->records[vector->size];
}

int32_t vec_std_delete_deep(vec_std* vector, int32_t index, destructor_fn destructor) {
    assert(vector != NULL && "vec_std_delete_deep: NULL vector");
    assert(destructor != NULL && "vec_std_delete_deep: NULL destructor");
    if (index < 0 || index >= vector->size) return 0;
    destructor(vector->records[index]);
    void** records = vector->records;
    memmove(&records[index], &records[index + 1], sizeof(void*) * (vector->size - index - 1));
    vector->size--;
    return 1;
}

void vec_std_free_shallow(vec_std* vector) {
    assert(vector != NULL && "vec_std_free_shallow: NULL vector");
    free(vector->records);
    free(vector);
}

void vec_std_free_deep(vec_std* vector, destructor_fn destructor) {
    assert(vector != NULL && "vec_std_free_deep: NULL vector");
    for (int32_t i = 0; i < vector->size; i++) {
        if (destructor) {
            destructor(vector->records[i]);
        } else {
            free(vector->records[i]);
        }
    }
    free(vector->records);
    free(vector);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_arena: Arena-allocated vector of pointers
///////////////////////////////////////////////////////////////////////////////////////////////////////////

vec_arena* vec_arena_create(int32_t size, allocator* alloc) {
    assert(size >= 1 && "vec_arena_create: size must be >= 1");
    assert(alloc != NULL && "vec_arena_create: NULL allocator");

    vec_arena* vector = ALLOC(alloc, sizeof(vec_arena));
    assert(vector != NULL && "vec_arena_create: allocation failed");

    vector->size = 0;
    vector->allocated_size = size;
    vector->alloc = alloc;

    void** records = ALLOC(alloc, sizeof(void*) * vector->allocated_size);
    assert(records != NULL && "vec_arena_create: allocation failed for records");

    memset(records, 0, sizeof(void*) * vector->allocated_size);

    vector->records = records;
    return vector;
}

int32_t vec_arena_insert(vec_arena* vector, int32_t index, void* insert_record) {
    assert(vector != NULL && "vec_arena_insert: NULL vector");
    assert(index >= 0 && index <= vector->size && "vec_arena_insert: index out of bounds");

    void** records = vector->records;

    if (vector->size < vector->allocated_size) {
        memmove(&records[index + 1], &records[index], (vector->size - index) * sizeof(void*));
        records[index] = insert_record;
        vector->size++;
        return 1;
    } else {
        int32_t new_allocated_size = (vector->allocated_size * 3 / 2) + 2;
        void** new_records = ALLOC(vector->alloc, sizeof(void*) * new_allocated_size);
        assert(new_records != NULL && "vec_arena_insert: arena allocation failed");

        memcpy(new_records, vector->records, index * sizeof(void*));
        new_records[index] = insert_record;
        memcpy(&new_records[index + 1], &vector->records[index], (vector->size - index) * sizeof(void*));
        memset(&new_records[vector->size + 1], 0, (new_allocated_size - vector->size - 1) * sizeof(void*));

        // old buffer becomes dead memory in arena - no free
        vector->records = new_records;
        vector->allocated_size = new_allocated_size;
        vector->size++;
        return 1;
    }

    return 0;
}

int32_t vec_arena_append(vec_arena* vector, void* insert_record) {
    assert(vector != NULL && "vec_arena_append: NULL vector");

    if (vector->size < vector->allocated_size) {
        vector->records[vector->size] = insert_record;
        vector->size++;
        return 1;
    }

    int32_t new_allocated_size = (vector->allocated_size * 3 / 2) + 2;
    void** new_records = ALLOC(vector->alloc, sizeof(void*) * new_allocated_size);
    assert(new_records != NULL && "vec_arena_append: arena allocation failed");

    for (int32_t i = 0; i < vector->size; i++) {
        new_records[i] = vector->records[i];
    }
    new_records[vector->size] = insert_record;

    // old buffer becomes dead memory in arena - no free
    vector->records = new_records;
    vector->allocated_size = new_allocated_size;
    vector->size++;

    return 1;
}

void* vec_arena_get(vec_arena* vector, int32_t index) {
    assert(vector != NULL && "vec_arena_get: NULL vector");
    if (index < 0 || index >= vector->size) return NULL;
    return vector->records[index];
}

int32_t vec_arena_delete(vec_arena* vector, int32_t index){
    assert(vector != NULL && "vec_arena_delete: NULL vector");
    if (index < 0 || index >= vector->size) return 0;
    void** records = vector->records;
    memmove(&records[index], &records[index + 1], sizeof(void*) * (vector->size - index - 1));
    vector->size--;
    return 1;
}
// we dont care about the resource we lose the pointer to here, because it lives in an arena
int32_t vec_arena_modify(vec_arena* vector, int32_t index, void* inplace_record){
    assert(vector != NULL && "vec_arena_modify: NULL vector");
    if (index < 0 || index >= vector->size) return 0;
    vector->records[index] = inplace_record;
    return 1;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_cc_std: Standard heap-allocated cache-contiguous vector
///////////////////////////////////////////////////////////////////////////////////////////////////////////

vec_cc_std* vec_cc_std_create(int32_t size, size_t element_type_size) {
    assert(size >= 1 && "vec_cc_std_create: size must be >= 1");
    assert(element_type_size > 0 && "vec_cc_std_create: element_type_size must be > 0");

    vec_cc_std* vector = malloc(sizeof(vec_cc_std));
    assert(vector != NULL && "vec_cc_std_create: malloc failed");

    vector->size = 0;
    vector->allocated_size = size;
    vector->element_size = element_type_size;

    void* records = malloc(element_type_size * vector->allocated_size);
    assert(records != NULL && "vec_cc_std_create: malloc failed for records");
    memset(records, 0, element_type_size * vector->allocated_size);

    vector->records = records;
    return vector;
}

int32_t vec_cc_std_insert(vec_cc_std* vector, int32_t index, void* insert_record) {
    assert(vector != NULL && "vec_cc_std_insert: NULL vector");
    assert(index >= 0 && index <= vector->size && "vec_cc_std_insert: index out of bounds");

    void* records = vector->records;

    if (vector->size < vector->allocated_size) {
        void* curr_ptr = (char*)records + (index * vector->element_size);
        if (curr_ptr == NULL) {
            memcpy(curr_ptr, insert_record, vector->element_size);
            vector->size++;
            return 1;
        } else {
            char temp[vector->element_size];
            void* set_record = insert_record;

            for (int32_t i = index; i < vector->size; i++) {
                void* curr_ptr = (char*)records + (i * vector->element_size);
                memcpy(&temp, curr_ptr, vector->element_size);
                memcpy(curr_ptr, set_record, vector->element_size);
                memcpy(set_record, &temp, vector->element_size);
            }

            void* last_ptr = (char*)records + (vector->size * vector->element_size);
            memcpy(last_ptr, set_record, vector->element_size);
            vector->size++;
            return 1;
        }
    } else {
        int32_t new_allocated_size = (vector->allocated_size * 3 / 2) + 2;
        void* new_records = malloc(new_allocated_size * vector->element_size);
        assert(new_records != NULL && "vec_cc_std_insert: realloc failed");

        memcpy(new_records, records, index * vector->element_size);
        memcpy((char*)new_records + (index * vector->element_size), insert_record, vector->element_size);
        memcpy((char*)new_records + ((index + 1) * vector->element_size),
            (char*)records + (index * vector->element_size),
            (vector->size - index) * vector->element_size);

        free(vector->records);
        vector->records = new_records;
        vector->allocated_size = new_allocated_size;
        vector->size++;
        return 1;
    }

    return 0;
}

int32_t vec_cc_std_append(vec_cc_std* vector, void* insert_record) {
    assert(vector != NULL && "vec_cc_std_append: NULL vector");
    void* records = vector->records;

    if (vector->size == vector->allocated_size) {
        vector->allocated_size = (vector->allocated_size * 3 / 2) + 2;
        void* new_records_ptr = malloc(vector->element_size * vector->allocated_size);
        assert(new_records_ptr != NULL && "vec_cc_std_append: realloc failed");

        memset(new_records_ptr, 0, vector->element_size * vector->allocated_size);
        memcpy(new_records_ptr, vector->records, vector->size * vector->element_size);

        void* set_ptr = (char*)new_records_ptr + (vector->size * vector->element_size);
        memcpy(set_ptr, insert_record, vector->element_size);

        free(vector->records);
        vector->records = new_records_ptr;
        vector->size = vector->size + 1;
        return 1;
    } else {
        void* set_ptr = (char*)records + (vector->size * vector->element_size);
        memcpy(set_ptr, insert_record, vector->element_size);
        vector->size = vector->size + 1;
        return 1;
    }
}

void* vec_cc_std_get(vec_cc_std* vector, int32_t index) {
    assert(vector != NULL && "vec_cc_std_get: NULL vector");
    if (index < 0 || index >= vector->size) return NULL;

    void* records = vector->records;
    void* idx_item = (char*)records + (index * vector->element_size);
    return idx_item;
}

void vec_cc_std_free(vec_cc_std* vector) {
    assert(vector != NULL && "vec_cc_std_free: NULL vector");
    free(vector->records);
    free(vector);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_cc_arena: Arena-allocated cache-coherent vector
///////////////////////////////////////////////////////////////////////////////////////////////////////////

vec_cc_arena* vec_cc_arena_create(int32_t size, size_t element_type_size, allocator* alloc) {
    assert(size >= 1 && "vec_cc_arena_create: size must be >= 1");
    assert(element_type_size > 0 && "vec_cc_arena_create: element_type_size must be > 0");
    assert(alloc != NULL && "vec_cc_arena_create: NULL allocator");

    vec_cc_arena* vector = ALLOC(alloc, sizeof(vec_cc_arena));
    assert(vector != NULL && "vec_cc_arena_create: allocation failed");

    vector->size = 0;
    vector->allocated_size = size;
    vector->element_size = element_type_size;
    vector->alloc = alloc;

    void* records = ALLOC(alloc, element_type_size * vector->allocated_size);
    assert(records != NULL && "vec_cc_arena_create: allocation failed for records");
    memset(records, 0, element_type_size * vector->allocated_size);

    vector->records = records;
    return vector;
}

int32_t vec_cc_arena_insert(vec_cc_arena* vector, int32_t index, void* insert_record) {
    assert(vector != NULL && "vec_cc_arena_insert: NULL vector");
    assert(index >= 0 && index <= vector->size && "vec_cc_arena_insert: index out of bounds");

    void* records = vector->records;

    if (vector->size < vector->allocated_size) {
        void* curr_ptr = (char*)records + (index * vector->element_size);
        if (curr_ptr == NULL) {
            memcpy(curr_ptr, insert_record, vector->element_size);
            vector->size++;
            return 1;
        } else {
            char temp[vector->element_size];
            void* set_record = insert_record;

            for (int32_t i = index; i < vector->size; i++) {
                void* curr_ptr = (char*)records + (i * vector->element_size);
                memcpy(&temp, curr_ptr, vector->element_size);
                memcpy(curr_ptr, set_record, vector->element_size);
                memcpy(set_record, &temp, vector->element_size);
            }

            void* last_ptr = (char*)records + (vector->size * vector->element_size);
            memcpy(last_ptr, set_record, vector->element_size);
            vector->size++;
            return 1;
        }
    } else {
        int32_t new_allocated_size = (vector->allocated_size * 3 / 2) + 2;
        void* new_records = ALLOC(vector->alloc, new_allocated_size * vector->element_size);
        assert(new_records != NULL && "vec_cc_arena_insert: arena allocation failed");

        memcpy(new_records, records, index * vector->element_size);
        memcpy((char*)new_records + (index * vector->element_size), insert_record, vector->element_size);
        memcpy((char*)new_records + ((index + 1) * vector->element_size),
            (char*)records + (index * vector->element_size),
            (vector->size - index) * vector->element_size);

        // old buffer becomes dead memory in arena - no free
        vector->records = new_records;
        vector->allocated_size = new_allocated_size;
        vector->size++;
        return 1;
    }

    return 0;
}

int32_t vec_cc_arena_append(vec_cc_arena* vector, void* insert_record) {
    assert(vector != NULL && "vec_cc_arena_append: NULL vector");
    void* records = vector->records;

    if (vector->size == vector->allocated_size) {
        vector->allocated_size = (vector->allocated_size * 3 / 2) + 2;
        void* new_records_ptr = ALLOC(vector->alloc, vector->element_size * vector->allocated_size);
        assert(new_records_ptr != NULL && "vec_cc_arena_append: arena allocation failed");

        memset(new_records_ptr, 0, vector->element_size * vector->allocated_size);
        memcpy(new_records_ptr, vector->records, vector->size * vector->element_size);

        void* set_ptr = (char*)new_records_ptr + (vector->size * vector->element_size);
        memcpy(set_ptr, insert_record, vector->element_size);

        // old buffer becomes dead memory in arena - no free
        vector->records = new_records_ptr;
        vector->size = vector->size + 1;
        return 1;
    } else {
        void* set_ptr = (char*)records + (vector->size * vector->element_size);
        memcpy(set_ptr, insert_record, vector->element_size);
        vector->size = vector->size + 1;
        return 1;
    }
}

void* vec_cc_arena_get(vec_cc_arena* vector, int32_t index) {
    assert(vector != NULL && "vec_cc_arena_get: NULL vector");
    if (index < 0 || index >= vector->size) return NULL;

    void* records = vector->records;
    void* idx_item = (char*)records + (index * vector->element_size);
    return idx_item;
}

int32_t vec_cc_arena_sorted_insert(vec_cc_arena* vector, void* element, int32_t (*cmp)(const void*, const void*)) {
    assert(vector != NULL && "vec_cc_arena_sorted_insert: NULL vector");
    assert(cmp != NULL && "vec_cc_arena_sorted_insert: NULL comparator");
    int32_t lo = 0;
    int32_t hi = vector->size;

    while (lo < hi) {
        int32_t mid = lo + (hi - lo) / 2;
        void* mid_elem = (char*)vector->records + (mid * vector->element_size);
        int32_t result = cmp(element, mid_elem);
        if (result < 0) {
            hi = mid;
        } else if (result > 0) {
            lo = mid + 1;
        } else {
            return -(mid + 1); // duplicate found, return negative (index+1)
        }
    }

    return vec_cc_arena_insert(vector, lo, element);
}

void* vec_cc_arena_bsearch(vec_cc_arena* vector, const void* key, int32_t (*cmp)(const void*, const void*)) {
    assert(vector != NULL && "vec_cc_arena_bsearch: NULL vector");
    assert(cmp != NULL && "vec_cc_arena_bsearch: NULL comparator");
    int32_t lo = 0;
    int32_t hi = vector->size - 1;

    while (lo <= hi) {
        int32_t mid = lo + (hi - lo) / 2;
        void* mid_elem = (char*)vector->records + (mid * vector->element_size);
        int32_t result = cmp(key, mid_elem);
        if (result < 0) {
            hi = mid - 1;
        } else if (result > 0) {
            lo = mid + 1;
        } else {
            return mid_elem;
        }
    }

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// vec_std_iterator: Iterator for vec_std
///////////////////////////////////////////////////////////////////////////////////////////////////////////

vec_std_iterator* vec_std_iterator_create(vec_std* vector) {
    vec_std_iterator* iterator = malloc(sizeof(vec_std_iterator));
    if (iterator == NULL) {
        return NULL;
    }
    iterator->curr_index = -1;
    iterator->vector = vector;
    return iterator;
}

bool vec_std_iterator_has_next(vec_std_iterator* iterator) {
    vec_std* vector = iterator->vector;
    if (vector->size <= (iterator->curr_index + 1)) {
        return false;
    }
    return true;
}

void vec_std_iterator_destroy(vec_std_iterator* iterator) {
    free(iterator);
}

void* vec_std_iterator_iterate(vec_std_iterator* iterator) {
    iterator->curr_index = iterator->curr_index + 1;
    return iterator->vector->records[iterator->curr_index];
}

llist* llist_create(allocator* alloc){
    llist* linked_list = ALLOC(alloc, sizeof(llist));
    if (linked_list == NULL){
        return NULL;
    }

    linked_list->head = NULL;
    linked_list->size = 0;
    linked_list->alloc = alloc;

    return linked_list;
}

int llist_insert(llist* llist, void* datum, int pos){
    if(llist->size < pos){
        return 0;
    }

    ll_node* insert_node = ALLOC(llist->alloc, sizeof(ll_node));
    if(insert_node == NULL){
        return 0;
    }
    ll_node* travel_node = llist->head;

    for(int i = 0; i<pos; i++){
        travel_node = travel_node->next;
    }
    
    ll_node* after_insert = travel_node->next;
    travel_node->next = insert_node;
    insert_node->datum = datum;
    insert_node->next = after_insert;

    llist->size = llist->size + 1; 

    return 1; 
}


void* llist_get(llist* llist, int pos){
    if(llist->size < pos){
        return 0;
    }

    ll_node* travel_node = llist->head;

    for(int i = 0; i==pos; i++){
        travel_node = travel_node->next;
    }

    return travel_node->datum; 
}

int random_level(int max_level) {
    int level = 0;
    while (rand() % 2 == 1 && level < max_level) {
        level++;
    }
    return level;
}

slist* skip_list_create(int max_level, allocator* alloc){
    slist* slist = ALLOC(alloc, sizeof(slist));

    if (slist == NULL) {
        return NULL;
    }

    slist->max_level = max_level;
    slist->current_level = 1;
    slist->alloc = alloc;

    slist_node* head = ALLOC(alloc, sizeof(slist_node));

    if (head == NULL) {
        return NULL;
    }

    slist_node** next_ptrs = ALLOC(alloc, sizeof(slist_node*)*max_level);

    if (next_ptrs == NULL) {
        return NULL;
    }
    //max level is <= not like size
    for(int i = 0; i<= max_level; i++){
        next_ptrs[i] = NULL;
    }

    head->datum = NULL;
    head->next = next_ptrs;
    slist->head = head;

    return slist;
}

bool skip_list_order_doc_id(void* inserted_datum, void* current){
    doc_id_pos* cast_curr = (doc_id_pos*) current;
    doc_id_pos* cast_insr = (doc_id_pos*) inserted_datum;

    return cast_curr->doc_id < cast_insr->doc_id;
}

// remove later, dont use
int skip_list_insert_num(slist* slist, unsigned long inserted_datum){
    slist_node* new_node = ALLOC(slist->alloc, sizeof(slist_node));
    if(new_node == NULL){
        return 0;
    }
    unsigned long* allocated_num = ALLOC(slist->alloc, sizeof(unsigned long));
    if (allocated_num == NULL){
        return 0;
    }
    *allocated_num = inserted_datum;
    new_node->datum = (void*) allocated_num;
    new_node->next = ALLOC(slist->alloc, sizeof(slist_node*) * slist->max_level);
    if (new_node->next == NULL) {
        return 0;
    }
    
    int insert_level = random_level(slist->max_level);

    if(insert_level>slist->current_level){
        slist->current_level = slist->current_level + 1;
        insert_level = slist->current_level;
    }

    slist_node* current = slist->head;
    for (int i = slist->current_level - 1; i >= 0; i--) {
        while (current->next[i] != NULL &&  *(unsigned long*)current->next[i]->datum < inserted_datum) {
            current = current->next[i];
        }

        if (i < insert_level) {
            new_node->next[i] = current->next[i];
            current->next[i] = new_node;
        }
    }

    return 1;
}


int skip_list_insert(slist* slist, void* inserted_datum, bool (*slist_order_func)(void*, void*)){
    slist_node* new_node = ALLOC(slist->alloc, sizeof(slist_node));
    if(new_node == NULL){
        return 0;
    }

    new_node->datum = inserted_datum;
    new_node->next = ALLOC(slist->alloc, sizeof(slist_node*) * slist->max_level);
    if (new_node->next == NULL) {
        return 0;
    }
    //null the pointers
    memset(new_node->next, 0, sizeof(slist_node*) * slist->max_level);

    int insert_level = random_level(slist->max_level);

    if(insert_level > slist->current_level){
        slist->current_level = slist->current_level + 1;
        insert_level = slist->current_level;
    }

    slist_node* current = slist->head;
    for (int i = slist->current_level - 1; i >= 0; i--) {
        while (current->next[i] != NULL && slist_order_func(inserted_datum, current->next[i])) {
            current = current->next[i];
        }

        if (i < insert_level) {
            new_node->next[i] = current->next[i];
            current->next[i] = new_node;
        }
    }

    return 1;
}

// !!! returned list has to be shallow freed not deep freed as it's full of pointers to data owned by skiplist !!!
int skip_list_get(slist* slist, vec_std* result) {
    slist_node* traverse_node = slist->head;

    if (result == NULL) {
        return 0; // fail allocation
    }

    while (traverse_node != NULL) {
        vec_std_append(result, traverse_node->datum);
        traverse_node = traverse_node->next[0];
    }

    return 1;
}

void skip_list_free_result(vec_std* result){
    vec_std_free_shallow(result);
}

buffer* buffer_create(size_t initial_capacity, allocator* alloc){
    buffer* buf = ALLOC(alloc, sizeof(buffer));
    if(buf == NULL){
        return NULL;
    }

    buf->data = ALLOC(alloc, initial_capacity);
    if(buf->data == NULL){
        return NULL;
    }

    buf->size = 0;
    buf->capacity = initial_capacity;
    buf->alloc = alloc;

    return buf;
}

int buffer_append(buffer* buf, const void* data, size_t len){
    // check if we need to resize
    if(buf->size + len > buf->capacity){
        size_t new_capacity = (buf->capacity * 3 / 2) + len;
        uint8_t* new_data = ALLOC(buf->alloc, new_capacity);
        if(new_data == NULL){
            return 0;
        }

        // copy existing data
        memcpy(new_data, buf->data, buf->size);

        // free old buffer
        free(buf->data);
        buf->data = new_data;
        buf->capacity = new_capacity;
    }

    // append new data
    memcpy(buf->data + buf->size, data, len);
    buf->size += len;

    return 1;
}

void buffer_destroy(buffer* buf){
    free(buf->data);
    free(buf);
}

buffer_std* buffer_std_create(size_t initial_capacity){
    buffer_std* buf = malloc(sizeof(buffer_std));
    if(buf == NULL){
        return NULL;
    }

    buf->data = malloc(initial_capacity);
    if(buf->data == NULL){
        free(buf);
        return NULL;
    }

    buf->size = 0;
    buf->capacity = initial_capacity;

    return buf;
}

int buffer_std_append(buffer_std* buf, const void* data, size_t len){
    if(buf->size + len > buf->capacity){
        size_t new_capacity = (buf->capacity * 3 / 2) + len;
        uint8_t* new_data = realloc(buf->data, new_capacity);
        if(new_data == NULL){
            return 0;
        }

        buf->data = new_data;
        buf->capacity = new_capacity;
    }

    memcpy(buf->data + buf->size, data, len);
    buf->size += len;

    return 1;
}

void buffer_std_free(buffer_std* buf){
    free(buf->data);
    free(buf);
}

