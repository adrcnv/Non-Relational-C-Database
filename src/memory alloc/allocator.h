#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

// Generic allocator function pointer
// ctx: allocator context (e.g., mem_alloc_manager*)
// size: bytes to allocate
// returns: pointer to allocated memory or NULL on failure
typedef void* (*alloc_fn)(void* ctx, size_t size);

// Allocator wrapper - can wrap malloc, arena allocator, etc.
typedef struct allocator allocator;
struct allocator {
    alloc_fn alloc;         // allocation function
    void* ctx;              // allocator context/state
};

// Standard malloc wrapper (stateless)
void* std_malloc_fn(void* ctx, size_t size);
allocator* allocator_create_std();

// Arena allocator wrapper (wraps mem_alloc_manager)
void* arena_alloc_fn(void* ctx, size_t size);
allocator* allocator_create_arena(void* mem_alloc_manager_ptr);

// Destroy allocator wrapper (does NOT destroy underlying allocator context)
void allocator_destroy(allocator* alloc);

// Helper macro for allocation
#define ALLOC(allocator, size) ((allocator)->alloc((allocator)->ctx, (size)))

#endif
