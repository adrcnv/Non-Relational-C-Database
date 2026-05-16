#ifndef FST_H
#define FST_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../memory alloc/allocator.h"

// ============================================================================
// FST - Finite State Transducer for term dictionary
// Maps strings to sequential ordinals (0, 1, 2, ...)
// Supports exact lookup and prefix enumeration
// ============================================================================

// Forward declarations
typedef struct fst_builder fst_builder;

typedef struct fst fst;
struct fst {
    uint8_t* data;
    size_t data_len;
    uint32_t root_addr;
};
typedef struct buffer_std buffer_std;

// Callback for prefix enumeration
// term: the matching term
// ordinal: its assigned ordinal
// ctx: user context
// return: true to continue enumeration, false to stop
typedef bool (*fst_prefix_callback)(const char* term, uint32_t ordinal, void* ctx);

// ============================================================================
// Builder API (transient, uses arena allocator)
// ============================================================================

// Create a new FST builder
// alloc: allocator to use for temporary structures (recommend arena/mem_alloc_manager)
fst_builder* fst_builder_create(allocator* alloc);

// Insert a term with its ordinal
// Terms must be inserted in lexicographic order
// term: UTF-8 encoded string
// ordinal: sequential ID (typically 0, 1, 2, ...)
// returns: 1 on success, 0 on failure
int fst_builder_insert(fst_builder* builder, const char* term, uint32_t ordinal);

// Compile the builder into a runtime FST
// Returns a new FST with a single malloc'd byte array
// Builder can be destroyed after this call
fst* fst_builder_finish(fst_builder* builder);

// Compile the builder and append FST bytes into an existing buffer
// Returns the root_addr as an absolute offset into the buffer
uint32_t fst_builder_finish_into_buffer(fst_builder* builder, buffer_std* buf);

// Destroy the builder (call after finish, or to abort)
void fst_builder_destroy(fst_builder* builder);

// ============================================================================
// Runtime FST API (persistent, single allocation)
// ============================================================================

// Exact lookup: find ordinal for a term
// term: UTF-8 string to look up
// out_ordinal: pointer to store the ordinal if found
// returns: 1 if found, 0 if not found
int fst_lookup(const fst* f, const char* term, uint32_t* out_ordinal);

// Prefix enumeration: call callback for each term matching prefix
// prefix: UTF-8 prefix to match
// callback: function to call for each match
// ctx: user context passed to callback
// returns: number of matches found
int fst_prefix_enumerate(const fst* f, const char* prefix, fst_prefix_callback callback, void* ctx);

// Destroy the FST
void fst_destroy(fst* f);

// Get statistics
size_t fst_size_bytes(const fst* f);

#endif
