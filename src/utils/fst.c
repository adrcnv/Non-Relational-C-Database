#include "fst.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

// ============================================================================
// Variable-length integer encoding (like protobuf)
// ============================================================================

// Encode uint32 to buffer, returns bytes written
static int encode_varint(uint8_t* buf, uint32_t val) {
    int i = 0;
    while (val >= 0x80) {
        buf[i++] = (uint8_t)((val & 0x7F) | 0x80);
        val >>= 7;
    }
    buf[i++] = (uint8_t)val;
    return i;
}

// Decode varint from buffer, updates ptr, returns value
static uint32_t decode_varint(const uint8_t** ptr) {
    uint32_t val = 0;
    int shift = 0;
    uint8_t byte;
    do {
        byte = **ptr;
        (*ptr)++;
        val |= (uint32_t)(byte & 0x7F) << shift;
        shift += 7;
    } while (byte & 0x80);
    return val;
}

// ============================================================================
// Builder structures (transient)
// ============================================================================

typedef struct builder_arc {
    uint8_t label;           // transition byte
    struct builder_node* target;
} builder_arc;

typedef struct builder_node {
    vec_arena* arcs;         // vec_arena of builder_arc*
    bool is_final;           // has output
    uint32_t output;         // ordinal (if final)
    uint64_t signature;      // for deduplication
    uint32_t compiled_addr;  // address in compiled bytes (0 = not compiled)
} builder_node;

struct fst_builder {
    allocator* alloc;
    builder_node* root;
    hash_m_arena* node_registry;   // signature -> node (for dedup)
    buffer* byte_buffer;     // growing byte array
    uint32_t next_addr;      // next write position
};

// ============================================================================
// Builder node operations
// ============================================================================

static builder_node* create_node(allocator* alloc, bool is_final, uint32_t output) {
    builder_node* node = ALLOC(alloc, sizeof(builder_node));
    if (!node) return NULL;

    node->arcs = vec_arena_create(4, alloc);
    if (!node->arcs) return NULL;

    node->is_final = is_final;
    node->output = output;
    node->signature = 0;
    node->compiled_addr = 0;

    return node;
}

static builder_arc* create_arc(allocator* alloc, uint8_t label, builder_node* target) {
    builder_arc* arc = ALLOC(alloc, sizeof(builder_arc));
    if (!arc) return NULL;

    arc->label = label;
    arc->target = target;

    return arc;
}

// Find arc with given label
static builder_arc* find_arc(builder_node* node, uint8_t label) {
    for (int32_t i = 0; i < node->arcs->size; i++) {
        builder_arc* arc = (builder_arc*)vec_arena_get(node->arcs, i);
        if (arc->label == label) {
            return arc;
        }
    }
    return NULL;
}

// Compute signature for node deduplication
static uint64_t compute_signature(builder_node* node) {
    uint64_t sig = node->is_final ? 1 : 0;
    sig = (sig << 1) | (node->output & 0xFFFFFFFF);

    for (int32_t i = 0; i < node->arcs->size; i++) {
        builder_arc* arc = (builder_arc*)vec_arena_get(node->arcs, i);
        sig ^= ((uint64_t)arc->label << 32) | (uint64_t)(uintptr_t)arc->target;
    }

    return sig;
}

// ============================================================================
// Builder public API
// ============================================================================

fst_builder* fst_builder_create(allocator* alloc) {
    fst_builder* builder = ALLOC(alloc, sizeof(fst_builder));
    if (!builder) return NULL;

    builder->alloc = alloc;
    builder->root = create_node(alloc, false, 0);
    if (!builder->root) return NULL;

    builder->node_registry = hash_m_arena_create(1024, alloc);
    if (!builder->node_registry) return NULL;

    builder->byte_buffer = buffer_create(4096, alloc);
    if (!builder->byte_buffer) return NULL;

    builder->next_addr = 0;

    return builder;
}

int fst_builder_insert(fst_builder* builder, const char* term, uint32_t ordinal) {
    if (!builder || !term) return 0;

    builder_node* node = builder->root;
    const uint8_t* bytes = (const uint8_t*)term;

    // Walk/create path for term
    for (int32_t i = 0; bytes[i] != '\0'; i++) {
        uint8_t label = bytes[i];
        builder_arc* arc = find_arc(node, label);

        if (!arc) {
            // Create new node and arc
            builder_node* new_node = create_node(builder->alloc, false, 0);
            if (!new_node) return 0;

            arc = create_arc(builder->alloc, label, new_node);
            if (!arc) return 0;

            vec_arena_append(node->arcs, arc);
        }

        node = arc->target;
    }

    // Mark final and set output
    node->is_final = true;
    node->output = ordinal;

    return 1;
}

// Compile a node to bytes (recursive, post-order)
static uint32_t compile_node(fst_builder* builder, builder_node* node) {
    // Already compiled?
    if (node->compiled_addr != 0) {
        return node->compiled_addr;
    }

    // Compile children first (post-order)
    for (int32_t i = 0; i < node->arcs->size; i++) {
        builder_arc* arc = (builder_arc*)vec_arena_get(node->arcs, i);
        compile_node(builder, arc->target);
    }

    // Now compile this node
    uint32_t addr = builder->next_addr;
    node->compiled_addr = addr;

    // Node format:
    // [flags:1byte][num_arcs:varint][arcs...][output:varint if final]

    uint8_t flags = 0;
    if (node->is_final) flags |= 0x01;

    buffer_append(builder->byte_buffer, &flags, 1);
    builder->next_addr++;

    // Num arcs
    uint8_t varint_buf[5];
    int varint_len = encode_varint(varint_buf, (uint32_t)node->arcs->size);
    buffer_append(builder->byte_buffer, varint_buf, varint_len);
    builder->next_addr += varint_len;

    // Arcs: [label:byte][target_addr:varint]
    for (int32_t i = 0; i < node->arcs->size; i++) {
        builder_arc* arc = (builder_arc*)vec_arena_get(node->arcs, i);

        buffer_append(builder->byte_buffer, &arc->label, 1);
        builder->next_addr++;

        varint_len = encode_varint(varint_buf, arc->target->compiled_addr);
        buffer_append(builder->byte_buffer, varint_buf, varint_len);
        builder->next_addr += varint_len;
    }

    // Output if final
    if (node->is_final) {
        varint_len = encode_varint(varint_buf, node->output);
        buffer_append(builder->byte_buffer, varint_buf, varint_len);
        builder->next_addr += varint_len;
    }

    return addr;
}

fst* fst_builder_finish(fst_builder* builder) {
    if (!builder) return NULL;

    // Compile all nodes
    uint32_t root_addr = compile_node(builder, builder->root);

    // Create runtime FST
    fst* f = malloc(sizeof(fst));
    if (!f) return NULL;

    f->data_len = builder->byte_buffer->size;
    f->data = malloc(f->data_len);
    if (!f->data) {
        free(f);
        return NULL;
    }

    // Copy compiled bytes
    memcpy(f->data, builder->byte_buffer->data, f->data_len);
    f->root_addr = root_addr;

    return f;
}

uint32_t fst_builder_finish_into_buffer(fst_builder* builder, buffer_std* buf) {
    if (!builder) return 0;

    uint32_t root_addr = compile_node(builder, builder->root);
    size_t base_offset = buf->size;

    buffer_std_append(buf, builder->byte_buffer->data, builder->byte_buffer->size);

    return base_offset + root_addr;
}

void fst_builder_destroy(fst_builder* builder) {
    // Builder uses arena allocator, nothing to free individually
    // Caller will destroy the allocator
    (void)builder;
}

// ============================================================================
// Runtime query operations
// ============================================================================

// Navigate to node following a path
static const uint8_t* navigate_to_prefix(const fst* f, const char* prefix) {
    const uint8_t* ptr = f->data + f->root_addr;
    const uint8_t* bytes = (const uint8_t*)prefix;

    for (int32_t i = 0; bytes[i] != '\0'; i++) {
        uint8_t target_label = bytes[i];

        // Read node
        uint8_t flags = *ptr++;
        uint32_t num_arcs = decode_varint(&ptr);

        // Find arc - must read ALL arcs to get past them
        uint32_t next_addr = 0;
        bool found = false;
        for (uint32_t j = 0; j < num_arcs; j++) {
            uint8_t label = *ptr++;
            uint32_t target_addr = decode_varint(&ptr);

            if (label == target_label) {
                next_addr = target_addr;
                found = true;
                // Don't break - need to read remaining arcs to skip past them
            }
        }

        // Skip output if this node was final (output comes after all arcs)
        if (flags & 0x01) {
            decode_varint(&ptr);
        }

        if (!found) {
            return NULL; // Prefix not in FST
        }

        // Now jump to the target node
        ptr = f->data + next_addr;
    }

    return ptr;
}

int fst_lookup(const fst* f, const char* term, uint32_t* out_ordinal) {
    if (!f || !term) return 0;

    const uint8_t* ptr = navigate_to_prefix(f, term);
    if (!ptr) return 0;

    // Check if this node is final
    uint8_t flags = *ptr++;
    if (!(flags & 0x01)) {
        return 0; // Not a complete term
    }

    // Skip arcs
    uint32_t num_arcs = decode_varint(&ptr);
    for (uint32_t i = 0; i < num_arcs; i++) {
        ptr++; // label
        decode_varint(&ptr); // target
    }

    // Read output
    *out_ordinal = decode_varint(&ptr);
    return 1;
}

// Recursive enumeration helper
static void enumerate_from_node(const fst* f, const uint8_t* ptr,
                                 char* prefix_buf, int prefix_len,
                                 fst_prefix_callback callback, void* ctx,
                                 int* count) {
    uint8_t flags = *ptr++;
    uint32_t num_arcs = decode_varint(&ptr);

    // Collect arcs
    typedef struct { uint8_t label; uint32_t addr; } arc_info;
    arc_info arcs[256]; // max arcs
    for (uint32_t i = 0; i < num_arcs; i++) {
        arcs[i].label = *ptr++;
        arcs[i].addr = decode_varint(&ptr);
    }

    // If final, call callback
    if (flags & 0x01) {
        uint32_t ordinal = decode_varint(&ptr);
        prefix_buf[prefix_len] = '\0';

        if (!callback(prefix_buf, ordinal, ctx)) {
            return; // User requested stop
        }
        (*count)++;
    }

    // Recurse into children
    for (uint32_t i = 0; i < num_arcs; i++) {
        prefix_buf[prefix_len] = (char)arcs[i].label;
        enumerate_from_node(f, f->data + arcs[i].addr,
                           prefix_buf, prefix_len + 1,
                           callback, ctx, count);
    }
}

int fst_prefix_enumerate(const fst* f, const char* prefix,
                         fst_prefix_callback callback, void* ctx) {
    if (!f || !callback) return 0;

    const uint8_t* ptr;
    char prefix_buf[256];
    int prefix_len = 0;

    if (prefix && prefix[0] != '\0') {
        ptr = navigate_to_prefix(f, prefix);
        if (!ptr) return 0; // Prefix not found

        // Copy prefix to buffer
        prefix_len = strlen(prefix);
        if (prefix_len >= 256) return 0;
        strcpy(prefix_buf, prefix);
    } else {
        // Empty prefix = enumerate all
        ptr = f->data + f->root_addr;
    }

    int count = 0;
    enumerate_from_node(f, ptr, prefix_buf, prefix_len, callback, ctx, &count);

    return count;
}

void fst_destroy(fst* f) {
    if (!f) return;
    free(f->data);
    free(f);
}

size_t fst_size_bytes(const fst* f) {
    return f ? f->data_len : 0;
}
