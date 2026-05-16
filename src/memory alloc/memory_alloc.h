#ifndef MEMORY_ALLOC_H
#define MEMORY_ALLOC_H

#include <string.h>
#include "../utils/utils.h"

#define DEFAULT_MEMORY_POOL_SIZE (1024 * 64) // 64 kB

typedef struct mem_allocator mem_allocator;
struct mem_allocator{
    uint8_t* memory_pool_ptr;
    uint8_t* current_ptr;
    size_t pool_size;
};

mem_allocator* mem_allocator_construct();
mem_allocator* mem_allocator_construct_with_size(size_t pool_size);
void mem_allocator_reset(mem_allocator* memory_allocator);
void mem_allocator_reset_nil(mem_allocator* memory_allocator);
void* mem_allocator_allocate(mem_allocator* memory_allocator, size_t size);
void mem_allocator_destroy(mem_allocator* memory_allocator);


// This data structure and its associated functions manage multiple memory pools in the event that 64 kilobytes is not enough
// Prefer using this over the raw memory allocator as in the event of running out of memory you're cooked
typedef struct mem_alloc_manager mem_alloc_manager;
struct mem_alloc_manager{
    vec_std* memory_pools;
    // index of memory pool we are currently allocating from
    uint8_t current_memory_pool;
    size_t pool_size;
};

mem_alloc_manager* mem_alloc_manager_construct();
mem_alloc_manager* mem_alloc_manager_construct_with_size(size_t pool_size);
void mem_alloc_manager_reset(mem_alloc_manager* manager);
void mem_alloc_manager_reset_nil(mem_alloc_manager* manager); //stale data annuling, possibly for safety, but too paranoid imo
void mem_alloc_manager_reset_hard(mem_alloc_manager* manager); //remove potential memory bloat
void* mem_alloc_manager_allocate(mem_alloc_manager* manager, size_t size);
void mem_alloc_manager_destroy(mem_alloc_manager* manager);


#endif