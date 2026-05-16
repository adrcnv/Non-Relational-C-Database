#include "query_compile.h"
#include "../input/tokenize/whitespace_tokenizer.h"
#include "../input/filter/standard_filter.h"
#include "../input/filter/lowercase_filter.h"
#include "../input/document_parse/document_parse.h"

// ---------------------------------------------------------------------------
// Query-time analysis — must mirror index-time pipeline in seg_writer.c:
//   whitespace_tokenize -> standard_filter -> lowercase_filter
// ---------------------------------------------------------------------------

static vec_arena* analyze_query_text(str raw_text, allocator* alloc) {
    field_value fv;
    fv.field_path = (str){0};
    fv.raw_text = raw_text;

    vec_arena* tokens = whitespace_tokenize(&fv, alloc);
    if (!tokens || tokens->size == 0) return NULL;

    tokens = standard_filter(tokens);
    tokens = lowercase_filter(tokens, alloc);

    return tokens;
}

// ---------------------------------------------------------------------------
// Recursive compile — post-order DFS (children before parent)
// ---------------------------------------------------------------------------

static query_node_iterator* compile_query_node(query_node* node, uint8_t* segment_data, allocator* alloc);

static query_node_iterator* compile_term(query_node* node, uint8_t* segment_data, allocator* alloc) {
    vec_arena* tokens = analyze_query_text(node->raw_text, alloc);
    if (!tokens || tokens->size == 0) return NULL;

    token* tok = (token*)vec_arena_get(tokens, 0);
    term_iterator* it = term_iterator_create(segment_data, node->field.string, tok->text.string, alloc);
    if (!it) return NULL;

    return (query_node_iterator*)it;
}

static query_node_iterator* compile_match(query_node* node, uint8_t* segment_data, allocator* alloc) {
    vec_arena* tokens = analyze_query_text(node->raw_text, alloc);
    if (!tokens || tokens->size == 0) return NULL;

    vec_arena* children = vec_arena_create(tokens->size, alloc);

    for (int32_t i = 0; i < tokens->size; i++) {
        token* tok = (token*)vec_arena_get(tokens, i);
        term_iterator* it = term_iterator_create(segment_data, node->field.string, tok->text.string, alloc);
        if (it) {
            vec_arena_append(children, it);
        }
    }

    if (children->size == 0) return NULL;
    if (children->size == 1) return (query_node_iterator*)vec_arena_get(children, 0);

    return (query_node_iterator*)or_iterator_create(children, alloc);
}

static query_node_iterator* compile_phrase(query_node* node, uint8_t* segment_data, allocator* alloc) {
    vec_arena* tokens = analyze_query_text(node->raw_text, alloc);
    if (!tokens || tokens->size == 0) return NULL;

    term_iterator** terms = ALLOC(alloc, sizeof(term_iterator*) * tokens->size);

    for (int32_t i = 0; i < tokens->size; i++) {
        token* tok = (token*)vec_arena_get(tokens, i);
        term_iterator* it = term_iterator_create(segment_data, node->field.string, tok->text.string, alloc);
        if (!it) return NULL;
        terms[i] = it;
    }

    if (tokens->size == 1) return (query_node_iterator*)terms[0];

    return (query_node_iterator*)phrase_iterator_create(terms, (uint32_t)tokens->size, alloc);
}

static query_node_iterator* compile_bool(query_node* node, uint8_t* segment_data, allocator* alloc) {
    query_node_iterator* must_it = NULL;
    query_node_iterator* should_it = NULL;
    query_node_iterator* must_not_it = NULL;

    // must -> and_iterator (any child NULL means intersection is empty)
    if (node->must->size > 0) {
        vec_arena* must_children = vec_arena_create(node->must->size, alloc);
        for (int32_t i = 0; i < node->must->size; i++) {
            query_node* child = (query_node*)vec_arena_get(node->must, i);
            query_node_iterator* child_it = compile_query_node(child, segment_data, alloc);
            if (!child_it) return NULL;
            vec_arena_append(must_children, child_it);
        }
        if (must_children->size == 1) {
            must_it = (query_node_iterator*)vec_arena_get(must_children, 0);
        } else {
            must_it = (query_node_iterator*)and_iterator_create(must_children, alloc);
        }
    }

    // should -> or_iterator (skip NULL children)
    if (node->should->size > 0) {
        vec_arena* should_children = vec_arena_create(node->should->size, alloc);
        for (int32_t i = 0; i < node->should->size; i++) {
            query_node* child = (query_node*)vec_arena_get(node->should, i);
            query_node_iterator* child_it = compile_query_node(child, segment_data, alloc);
            if (child_it) {
                vec_arena_append(should_children, child_it);
            }
        }
        if (should_children->size == 1) {
            should_it = (query_node_iterator*)vec_arena_get(should_children, 0);
        } else if (should_children->size > 1) {
            should_it = (query_node_iterator*)or_iterator_create(should_children, alloc);
        }
    }

    // must_not -> or_iterator of negatives (missing negatives are harmless)
    if (node->must_not->size > 0) {
        vec_arena* mustnot_children = vec_arena_create(node->must_not->size, alloc);
        for (int32_t i = 0; i < node->must_not->size; i++) {
            query_node* child = (query_node*)vec_arena_get(node->must_not, i);
            query_node_iterator* child_it = compile_query_node(child, segment_data, alloc);
            if (child_it) {
                vec_arena_append(mustnot_children, child_it);
            }
        }
        if (mustnot_children->size == 1) {
            must_not_it = (query_node_iterator*)vec_arena_get(mustnot_children, 0);
        } else if (mustnot_children->size > 1) {
            must_not_it = (query_node_iterator*)or_iterator_create(mustnot_children, alloc);
        }
    }

    // Combine: positive from must (AND) or should (OR), then filter with must_not
    query_node_iterator* positive = NULL;
    if (must_it) {
        positive = must_it;
    } else if (should_it) {
        positive = should_it;
    } else {
        return NULL;
    }

    if (must_not_it) {
        vec_arena* not_children = vec_arena_create(2, alloc);
        vec_arena_append(not_children, positive);
        vec_arena_append(not_children, must_not_it);
        return (query_node_iterator*)not_iterator_create(not_children, alloc);
    }

    return positive;
}

static query_node_iterator* compile_query_node(query_node* node, uint8_t* segment_data, allocator* alloc) {
    if (!node) return NULL;

    switch (node->query_type) {
        case QUERY_TERM:   return compile_term(node, segment_data, alloc);
        case QUERY_MATCH:  return compile_match(node, segment_data, alloc);
        case QUERY_PHRASE: return compile_phrase(node, segment_data, alloc);
        case QUERY_BOOL:   return compile_bool(node, segment_data, alloc);
        default:           return NULL;
    }
}

query_node_iterator* query_compile(query_node* root, uint8_t* segment_data, allocator* alloc) {
    if (!root || !segment_data || !alloc) return NULL;
    return compile_query_node(root, segment_data, alloc);
}
