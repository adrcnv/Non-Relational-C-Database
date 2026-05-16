#include "query_node.h"

query_node* query_node_create(uint32_t query_type, str field, str raw_text, str analyzed_text, allocator* alloc){
    query_node* node = ALLOC(alloc, sizeof(query_node));

    node->query_type = query_type;
    // str values are copied by value. Their underlying bytes must be arena-allocated
    // (parse_leaf in query_parse.c does this via arena_str_dup, copying out of cJSON
    // before cJSON_Delete runs). The query arena owns the whole tree + its strings;
    // reset the arena and everything goes.
    node->field = field;
    node->raw_text = raw_text;
    node->analyzed_text = analyzed_text;
    node->must = vec_arena_create(1, alloc);
    node->should = vec_arena_create(1, alloc);
    node->must_not = vec_arena_create(1, alloc);

    return node;
}

void query_node_append_must(query_node* parent, query_node* child){
    vec_arena_append(parent->must, child);
}
void query_node_append_should(query_node* parent, query_node* child){
    vec_arena_append(parent->should, child);
}
void query_node_append_must_not(query_node* parent, query_node* child){
    vec_arena_append(parent->must_not, child);
}
