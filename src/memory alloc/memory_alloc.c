#include "memory_alloc.h"


mem_allocator* mem_allocator_construct_with_size(size_t pool_size){
    mem_allocator* memory_allocator = malloc(sizeof(mem_allocator));
    if (memory_allocator == NULL){
        return NULL;
    }

    memory_allocator->memory_pool_ptr = malloc(pool_size);
    if (memory_allocator->memory_pool_ptr == NULL){
        free(memory_allocator);
        return NULL;
    }
    memory_allocator->current_ptr = memory_allocator->memory_pool_ptr;
    memory_allocator->pool_size = pool_size;

    return memory_allocator;
}

mem_allocator* mem_allocator_construct(){
    return mem_allocator_construct_with_size(DEFAULT_MEMORY_POOL_SIZE);
}

// We don't deallocate the allocator memory it's working with in its default modus operandi as it's useless overhead
// beware of dangling pointers
void mem_allocator_reset(mem_allocator* memory_allocator) {
    memory_allocator->current_ptr = memory_allocator->memory_pool_ptr;
}

// Nil all data before resetting, rarely useful
void mem_allocator_reset_nil(mem_allocator* memory_allocator) {
    memory_allocator->current_ptr = memory_allocator->memory_pool_ptr;
    memset(memory_allocator->memory_pool_ptr, 0, memory_allocator->pool_size);
}

void*  mem_allocator_allocate(mem_allocator* memory_allocator, size_t size) {
    if (memory_allocator->current_ptr + size > memory_allocator->memory_pool_ptr + memory_allocator->pool_size) {
        // not enough memory left
        return NULL;
    }

    void* allocated_memory = memory_allocator->current_ptr;
    memory_allocator->current_ptr += size; // move the pointer forward by the requested size
    return allocated_memory;
}

// should be done only at the end of its lifetime with no dangling pointers
void mem_allocator_destroy(mem_allocator* memory_allocator){
    free(memory_allocator->memory_pool_ptr);
    free(memory_allocator);
}


mem_alloc_manager* mem_alloc_manager_construct_with_size(size_t pool_size){
    mem_alloc_manager* manager = malloc(sizeof(mem_alloc_manager));
    if(manager == NULL){
        return NULL;
    }

    manager->memory_pools = vec_std_create(4);
    if(manager->memory_pools == NULL){
        free(manager);
        return NULL;
    }

    mem_allocator* allocator = mem_allocator_construct_with_size(pool_size);
    if(allocator == NULL){
        vec_std_free_shallow(manager->memory_pools);
        free(manager);
        return NULL;
    }
    vec_std_append(manager->memory_pools, allocator);

    manager->current_memory_pool = 0;
    manager->pool_size = pool_size;

    return manager;
}

mem_alloc_manager* mem_alloc_manager_construct(){
    return mem_alloc_manager_construct_with_size(DEFAULT_MEMORY_POOL_SIZE);
}

void* mem_alloc_manager_allocate(mem_alloc_manager* manager, size_t size){
    mem_allocator* current_allocator = vec_std_get(manager->memory_pools, manager->current_memory_pool);
    void* allocated_memory = mem_allocator_allocate(current_allocator, size);
    if(allocated_memory != NULL){
        return allocated_memory;
    }else{
        // Check if there's already a next pool allocated (from previous cycle)
        if(manager->memory_pools->size > manager->current_memory_pool + 1){
            manager->current_memory_pool = manager->current_memory_pool + 1;
            current_allocator = vec_std_get(manager->memory_pools, manager->current_memory_pool);
            void* allocated_memory = mem_allocator_allocate(current_allocator, size);

            if(allocated_memory == NULL){
                // Allocation larger than pool size
                return NULL;
            }

            return allocated_memory;
        }else{
            // Need to create a new pool
            mem_allocator* new_allocator = mem_allocator_construct_with_size(manager->pool_size);
            if(new_allocator == NULL){
                return NULL;
            }
            vec_std_append(manager->memory_pools, new_allocator);
            manager->current_memory_pool = manager->current_memory_pool + 1;

            void* allocated_memory = mem_allocator_allocate(new_allocator, size);
            return allocated_memory;
        }
    }
}

void mem_alloc_manager_destroy(mem_alloc_manager* manager){
    // Free ALL pools in the vector, not just up to current_memory_pool
    for(int32_t i = manager->memory_pools->size - 1; i >= 0; i--){
        mem_allocator* allocator = (mem_allocator*)vec_std_get(manager->memory_pools, i);
        mem_allocator_destroy(allocator);
    }
    vec_std_free_shallow(manager->memory_pools);
    free(manager);
}


void mem_alloc_manager_reset(mem_alloc_manager* manager){
    vec_std* mem_pools = manager->memory_pools;

    // Reset all allocated pools so they can be reused
    // We keep all pools around for reuse in the next cycle
    for(int32_t i = 0; i < mem_pools->size; i++){
        mem_allocator* allocator = vec_std_get(mem_pools, i);
        mem_allocator_reset(allocator);
    }

    // Start allocating from the first pool again
    manager->current_memory_pool = 0;
}

// destroy all but one mem_alloc (frees up alot of memory, but will have to reallocate it on next cycle,
// saving potential long term bloat due to one unusually large memory hog stretching an allocator out)
void mem_alloc_manager_reset_hard(mem_alloc_manager* manager){
    vec_std* mem_pools = manager->memory_pools;

    // Destroy all allocated pools to free up memory
    for(int32_t i = mem_pools->size; i > 0; i--){
        mem_allocator* allocator = vec_std_get(mem_pools, i);
        mem_allocator_destroy(allocator);
    }

    // keep the first one
    mem_allocator* first_allocator = vec_std_get(mem_pools, 0);
    mem_allocator_reset(first_allocator);
    
    // Start allocating from the first pool again
    manager->current_memory_pool = 0;
}

void mem_alloc_manager_reset_nil(mem_alloc_manager* manager){
    vec_std* mem_pools = manager->memory_pools;

    // Nil reset all pools (zeros memory)
    for(int32_t i = 0; i < mem_pools->size; i++){
        mem_allocator* allocator = vec_std_get(mem_pools, i);
        mem_allocator_reset_nil(allocator);
    }

    // Start allocating from the first pool again
    manager->current_memory_pool = 0;
}
