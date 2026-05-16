#include "allocator.h"
#include "memory_alloc.h"
#include <stdlib.h>

// Standard malloc wrapper function
void* std_malloc_fn(void* ctx, size_t size) {
    (void)ctx; // unused
    return malloc(size);
}

// Arena allocator wrapper function
void* arena_alloc_fn(void* ctx, size_t size) {
    mem_alloc_manager* manager = (mem_alloc_manager*)ctx;
    return mem_alloc_manager_allocate(manager, size);
}

// Create standard malloc-based allocator
allocator* allocator_create_std() {
    allocator* alloc = (allocator*)malloc(sizeof(allocator));
    if (alloc == NULL) {
        return NULL;
    }
    alloc->alloc = std_malloc_fn;
    alloc->ctx = NULL;
    return alloc;
}

// Create arena-based allocator
allocator* allocator_create_arena(void* mem_alloc_manager_ptr) {
    allocator* alloc = (allocator*)malloc(sizeof(allocator));
    if (alloc == NULL) {
        return NULL;
    }
    alloc->alloc = arena_alloc_fn;
    alloc->ctx = mem_alloc_manager_ptr;
    return alloc;
}

// Destroy allocator wrapper (NOT the underlying context)
void allocator_destroy(allocator* alloc) {
    free(alloc);
}
