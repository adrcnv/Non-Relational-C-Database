#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#define MEMORY_POOL_SIZE 1024 * 1024 // 1 MB

// Structure representing a free block in the memory pool
typedef struct FreeBlock {
    size_t size;                // Size of the block (including header)
    struct FreeBlock* next;     // Pointer to the next free block
} FreeBlock;

// Global variables for the memory pool and the free list
static uint8_t memory_pool[MEMORY_POOL_SIZE];
static FreeBlock* free_list;

// Initialize the memory allocator
void init_allocator() {
    free_list = (FreeBlock*)memory_pool;
    free_list->size = MEMORY_POOL_SIZE;
    free_list->next = NULL;
}

// Allocate memory from the memory pool
void* allocate(size_t size) {
    // Align size to the nearest multiple of sizeof(void*)
    size = (size + sizeof(void*) - 1) & ~(sizeof(void*) - 1);

    // Include space for the block header
    size += sizeof(FreeBlock);

    FreeBlock* prev = NULL;
    FreeBlock* current = free_list;

    while (current != NULL) {
        if (current->size >= size) {
            // Found a suitable block
            if (current->size > size + sizeof(FreeBlock)) {
                // Split the block
                FreeBlock* new_block = (FreeBlock*)((uint8_t*)current + size);
                new_block->size = current->size - size;
                new_block->next = current->next;

                current->size = size;

                if (prev) {
                    prev->next = new_block;
                } else {
                    free_list = new_block;
                }
            } else {
                // Use the entire block
                if (prev) {
                    prev->next = current->next;
                } else {
                    free_list = current->next;
                }
            }

            // Return the memory after the header
            return (void*)((uint8_t*)current + sizeof(FreeBlock));
        }

        prev = current;
        current = current->next;
    }

    // No suitable block found
    return NULL;
}

// Free allocated memory
void deallocate(void* ptr) {
    if (ptr == NULL) {
        return;
    }

    // Get the block header
    FreeBlock* block = (FreeBlock*)((uint8_t*)ptr - sizeof(FreeBlock));

    // Add the block back to the free list (sorted by address)
    FreeBlock* prev = NULL;
    FreeBlock* current = free_list;

    while (current != NULL && current < block) {
        prev = current;
        current = current->next;
    }

    block->next = current;

    if (prev) {
        prev->next = block;
    } else {
        free_list = block;
    }

    // Coalesce adjacent blocks
    if (block->next && (uint8_t*)block + block->size == (uint8_t*)block->next) {
        block->size += block->next->size;
        block->next = block->next->next;
    }

    if (prev && (uint8_t*)prev + prev->size == (uint8_t*)block) {
        prev->size += block->size;
        prev->next = block->next;
    }
}

// Utility function to display the free list
void print_free_list() {
    printf("Free list:\n");
    FreeBlock* current = free_list;
    while (current != NULL) {
        printf("Block at %p, size: %zu\n", (void*)current, current->size);
        current = current->next;
    }
}
