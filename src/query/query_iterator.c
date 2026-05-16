#include "query_iterator.h"
#include "../segment/segment.h"
#include <stdlib.h>
#include <stdbool.h>

static int cmp_query_node_iterator(const void* l, const void* r){
    const query_node_iterator* l_it = *(const query_node_iterator**)l;
    const query_node_iterator* r_it = *(const query_node_iterator**)r;
    if (l_it->cost < r_it->cost) return -1;
    if (l_it->cost > r_it->cost) return  1;
    return 0;
}

term_iterator* term_iterator_create(uint8_t* segment_ptr, const char* field, const char* term, allocator* alloc){
    size_t field_off = segment_find_field(segment_ptr, field);
    if (field_off == 0) return NULL;

    size_t term_off = segment_field_find_term(segment_ptr, field_off, term);
    if (term_off == 0) return NULL;

    term_iterator* iterator = ALLOC(alloc, sizeof(term_iterator));
    size_t posting_off = segment_term_first_posting(segment_ptr, term_off);
    uint32_t posting_count = segment_term_posting_count(segment_ptr, term_off);

    iterator->segment_data_ptr = segment_ptr;
    iterator->posting_offset = posting_off;
    iterator->term_offset = term_off;
    iterator->posting_count = posting_count;
    iterator->postings_remaining = posting_count;
    iterator->base.advance = (void*)term_iterator_advance;
    iterator->base.current_doc_id = UINT32_MAX;
    iterator->base.cost = posting_count;

    return iterator;
}

uint32_t term_iterator_advance(term_iterator* iterator, uint32_t target){
    uint32_t skip_idx = 0;
    size_t jumped = segment_term_skip_to(iterator->segment_data_ptr, iterator->term_offset, target, &skip_idx);

    if (jumped && jumped > iterator->posting_offset) {
        // skip entry k points to posting (k+1)*SKIP_INTERVAL
        uint32_t postings_consumed = (skip_idx + 1) * SKIP_INTERVAL;
        iterator->postings_remaining = iterator->posting_count - postings_consumed;
        iterator->posting_offset = jumped;
    }

    while (iterator->postings_remaining > 0) {
        uint32_t doc_id = segment_posting_doc_id(iterator->segment_data_ptr, iterator->posting_offset);
        if (doc_id >= target) {
            iterator->current_posting_offset = iterator->posting_offset;
            iterator->posting_offset = segment_posting_next(iterator->segment_data_ptr, iterator->posting_offset);
            iterator->postings_remaining--;
            iterator->base.current_doc_id = doc_id;
            return doc_id;
        }
        iterator->posting_offset = segment_posting_next(iterator->segment_data_ptr, iterator->posting_offset);
        iterator->postings_remaining--;
    }
    iterator->base.current_doc_id = UINT32_MAX;
    return UINT32_MAX;
}

and_iterator* and_iterator_create(vec_arena* children, allocator* alloc){
    and_iterator* iterator = ALLOC(alloc, sizeof(and_iterator));

    qsort(children->records, children->size, sizeof(void*), cmp_query_node_iterator);

    iterator->base.advance = (void*)and_iterator_advance;
    iterator->base.current_doc_id = UINT32_MAX;
    iterator->children = children;

    query_node_iterator* least_cost_child = vec_arena_get(children, 0);
    iterator->base.cost = least_cost_child->cost;

    return iterator;
}

uint32_t and_iterator_advance(and_iterator* iterator, uint32_t target){
    query_node_iterator* driver = (query_node_iterator*)vec_arena_get(iterator->children, 0);
    uint32_t candidate;
    if (driver->current_doc_id != UINT32_MAX && driver->current_doc_id >= target) {
        candidate = driver->current_doc_id;
    } else {
        candidate = driver->advance(driver, target);
    }

    while (candidate != UINT32_MAX) {
        bool all_match = true;
        for (int32_t i = 1; i < iterator->children->size; i++) {
            query_node_iterator* child = (query_node_iterator*)vec_arena_get(iterator->children, i);
            uint32_t child_doc;
            if (child->current_doc_id != UINT32_MAX && child->current_doc_id >= candidate) {
                child_doc = child->current_doc_id;
            } else {
                child_doc = child->advance(child, candidate);
            }
            if (child_doc == UINT32_MAX) {
                iterator->base.current_doc_id = UINT32_MAX;
                return UINT32_MAX;
            }
            if (child_doc > candidate) {
                candidate = driver->advance(driver, child_doc);
                all_match = false;
                break;
            }
        }
        if (all_match) {
            iterator->base.current_doc_id = candidate;
            return candidate;
        }
    }

    iterator->base.current_doc_id = UINT32_MAX;
    return UINT32_MAX;
}

or_iterator* or_iterator_create(vec_arena* children, allocator* alloc){
    or_iterator* iterator = ALLOC(alloc, sizeof(or_iterator));

    qsort(children->records, children->size, sizeof(void*), cmp_query_node_iterator);

    iterator->base.advance = (void*)or_iterator_advance;
    iterator->base.current_doc_id = UINT32_MAX;
    iterator->children = children;

    query_node_iterator* least_cost_child = vec_arena_get(children, 0);
    iterator->base.cost = least_cost_child->cost;

    return iterator;
}

uint32_t or_iterator_advance(or_iterator* iterator, uint32_t target){
    uint32_t min_doc = UINT32_MAX;
    for (int32_t i = 0; i < iterator->children->size; i++) {
        query_node_iterator* child_iterator = (query_node_iterator*) vec_arena_get(iterator->children, i);
        uint32_t child_doc;
        if (child_iterator->current_doc_id != UINT32_MAX && child_iterator->current_doc_id >= target) {
            child_doc = child_iterator->current_doc_id;
        } else {
            child_doc = child_iterator->advance(child_iterator, target);
        }
        if (child_doc < min_doc) min_doc = child_doc;
    }

    iterator->base.current_doc_id = min_doc;
    return min_doc;
}


not_iterator* not_iterator_create(vec_arena* children, allocator* alloc){
    not_iterator* iterator = ALLOC(alloc, sizeof(not_iterator));

    // children[0] = positive, children[1] = negative — order is contract, do not sort
    iterator->base.advance = (void*)not_iterator_advance;
    iterator->base.current_doc_id = UINT32_MAX;
    iterator->children = children;

    query_node_iterator* positive = vec_arena_get(children, 0);
    iterator->base.cost = positive->cost;

    return iterator;
}

uint32_t not_iterator_advance(not_iterator* iterator, uint32_t target){
    query_node_iterator* positive = (query_node_iterator*)vec_arena_get(iterator->children, 0);
    uint32_t positive_doc_id;
    if (positive->current_doc_id != UINT32_MAX && positive->current_doc_id >= target) {
        positive_doc_id = positive->current_doc_id;
    } else {
        positive_doc_id = positive->advance(positive, target);
    }

    query_node_iterator* negative = (query_node_iterator*)vec_arena_get(iterator->children, 1);

    while (positive_doc_id != UINT32_MAX) {
        uint32_t negative_doc_id;
        if (negative->current_doc_id != UINT32_MAX && negative->current_doc_id >= positive_doc_id) {
            negative_doc_id = negative->current_doc_id;
        } else {
            negative_doc_id = negative->advance(negative, positive_doc_id);
        }
        if (negative_doc_id != positive_doc_id) {
            iterator->base.current_doc_id = positive_doc_id;
            return positive_doc_id;
        }
        positive_doc_id = positive->advance(positive, positive_doc_id + 1);
    }

    iterator->base.current_doc_id = UINT32_MAX;
    return UINT32_MAX;
}

uint32_t term_iterator_position_count(term_iterator* iterator){
    return segment_posting_position_count(iterator->segment_data_ptr, iterator->current_posting_offset);
}

uint32_t term_iterator_position_at(term_iterator* iterator, uint32_t index){
    return segment_posting_position_at(iterator->segment_data_ptr, iterator->current_posting_offset, index);
}

static bool term_has_position(term_iterator* ti, uint32_t target_pos) {
    uint32_t count = term_iterator_position_count(ti);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t pos = term_iterator_position_at(ti, i);
        if (pos == target_pos) return true;
        if (pos > target_pos)  return false;  // positions are sorted
    }
    return false;
}

static bool phrase_positions_match(phrase_iterator* pi) {
    term_iterator* first = pi->terms[0];
    uint32_t count = term_iterator_position_count(first);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t base_pos = term_iterator_position_at(first, i);
        bool match = true;
        for (uint32_t t = 1; t < pi->term_count; t++) {
            if (!term_has_position(pi->terms[t], base_pos + t)) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

phrase_iterator* phrase_iterator_create(term_iterator** terms, uint32_t term_count, allocator* alloc){
    phrase_iterator* iterator = ALLOC(alloc, sizeof(phrase_iterator));

    vec_arena* children = vec_arena_create(term_count, alloc);
    for (uint32_t i = 0; i < term_count; i++) {
        vec_arena_append(children, terms[i]);
    }

    iterator->and_child  = and_iterator_create(children, alloc);
    iterator->terms      = terms;
    iterator->term_count = term_count;
    iterator->base.advance = (void*)phrase_iterator_advance;
    iterator->base.current_doc_id = UINT32_MAX;
    iterator->base.cost = iterator->and_child->base.cost;

    return iterator;
}

uint32_t phrase_iterator_advance(phrase_iterator* iterator, uint32_t target){
    query_node_iterator* and_base = (query_node_iterator*)iterator->and_child;
    uint32_t doc = and_base->advance(and_base, target);

    while (doc != UINT32_MAX) {
        if (phrase_positions_match(iterator)) {
            iterator->base.current_doc_id = doc;
            return doc;
        }
        doc = and_base->advance(and_base, doc + 1);
    }

    iterator->base.current_doc_id = UINT32_MAX;
    return UINT32_MAX;
}
