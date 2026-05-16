#include "query_parse.h"
#include "cjson/cJSON.h"
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------------------
// Grammar (Elasticsearch-style DSL, simplified):
//
//   root       := { "query": <node> }
//   <node>     := { "<type>": <body> }       // exactly one key
//   <type>     := "bool" | "term" | "match" | "match_phrase"
//   bool body  := { "must"?: <clause>, "should"?: <clause>, "must_not"?: <clause> }
//   <clause>   := <node> | [ <node>, <node>, ... ]
//   leaf body  := { "<field>": "<value>" }   // one key
//
// Each recursive call matches a grammar production. No state-passing tricks.
// ---------------------------------------------------------------------------

static query_node* parse_node(cJSON* node_json, allocator* alloc);
static query_node* parse_bool(cJSON* bool_item, allocator* alloc);
static query_node* parse_leaf(uint32_t type, cJSON* leaf_item, allocator* alloc);
static void        parse_clause(cJSON* clause_item, query_node* parent,
                                uint32_t clause_kind, allocator* alloc);
static void        append_to_clause(query_node* parent, query_node* child,
                                    uint32_t clause_kind);

// Copies bytes out of cJSON-owned storage into the arena. Returns an empty str
// (string == NULL) on failure or NULL input. Caller checks .string for absence.
static str arena_str_dup(const char* src, allocator* alloc) {
    if (!src) return (str){0};
    size_t len = strlen(src);
    char* dst = ALLOC(alloc, len + 1);
    if (!dst) return (str){0};
    memcpy(dst, src, len + 1);
    return (str){.len = (uint32_t)len, .string = dst};
}

query_node* parse_query(char* string_content, allocator* alloc) {
    cJSON* root = cJSON_Parse(string_content);
    if (root == NULL) {
        printf("Error parsing query JSON.\n");
        return NULL;
    }

    cJSON* query_body = cJSON_GetObjectItem(root, "query");
    if (!query_body) {
        cJSON_Delete(root);
        return NULL;
    }

    query_node* head = parse_node(query_body, alloc);

    cJSON_Delete(root);
    return head;
}

// node_json is an object with exactly one key naming the node type.
static query_node* parse_node(cJSON* node_json, allocator* alloc) {
    if (!cJSON_IsObject(node_json)) return NULL;

    cJSON* first = node_json->child;
    if (!first || !first->string) return NULL;

    const char* type = first->string;

    if (strcmp(type, "bool") == 0) {
        return parse_bool(first, alloc);
    }
    if (strcmp(type, "term") == 0) {
        return parse_leaf(QUERY_TERM, first, alloc);
    }
    if (strcmp(type, "match") == 0) {
        return parse_leaf(QUERY_MATCH, first, alloc);
    }
    if (strcmp(type, "match_phrase") == 0) {
        return parse_leaf(QUERY_PHRASE, first, alloc);
    }
    return NULL;
}

// bool_item is the cJSON item whose string is "bool"; its children are
// "must" / "should" / "must_not".
static query_node* parse_bool(cJSON* bool_item, allocator* alloc) {
    query_node* node = query_node_create(QUERY_BOOL, (str){0}, (str){0}, (str){0}, alloc);
    if (!node) return NULL;

    cJSON* clause = NULL;
    cJSON_ArrayForEach(clause, bool_item) {
        const char* clause_name = clause->string;
        if (!clause_name) continue;

        if (strcmp(clause_name, "must") == 0) {
            parse_clause(clause, node, CLAUSE_PARSE_MUST, alloc);
        } else if (strcmp(clause_name, "should") == 0) {
            parse_clause(clause, node, CLAUSE_PARSE_SHOULD, alloc);
        } else if (strcmp(clause_name, "must_not") == 0) {
            parse_clause(clause, node, CLAUSE_PARSE_MUST_NOT, alloc);
        }
    }
    return node;
}

// clause_item's value is either a single node object or an array of node objects.
static void parse_clause(cJSON* clause_item, query_node* parent,
                         uint32_t clause_kind, allocator* alloc) {
    if (cJSON_IsArray(clause_item)) {
        cJSON* elem = NULL;
        cJSON_ArrayForEach(elem, clause_item) {
            query_node* child = parse_node(elem, alloc);
            if (child) append_to_clause(parent, child, clause_kind);
        }
    } else if (cJSON_IsObject(clause_item)) {
        query_node* child = parse_node(clause_item, alloc);
        if (child) append_to_clause(parent, child, clause_kind);
    }
}

static void append_to_clause(query_node* parent, query_node* child,
                             uint32_t clause_kind) {
    switch (clause_kind) {
        case CLAUSE_PARSE_MUST:     query_node_append_must(parent, child);     break;
        case CLAUSE_PARSE_SHOULD:   query_node_append_should(parent, child);   break;
        case CLAUSE_PARSE_MUST_NOT: query_node_append_must_not(parent, child); break;
    }
}

// leaf_item is { "<field>": "<value>" }. First child's string is field name,
// its value is raw_text. analyzed_text is left NULL — filled at compile time
// when iterators are built and the per-field analyzer runs.
static query_node* parse_leaf(uint32_t type, cJSON* leaf_item, allocator* alloc) {
    if (!cJSON_IsObject(leaf_item)) return NULL;

    cJSON* field_kv = leaf_item->child;
    if (!field_kv || !field_kv->string) return NULL;
    if (!cJSON_IsString(field_kv)) return NULL;

    str field_str = arena_str_dup(field_kv->string, alloc);
    str raw_str   = arena_str_dup(cJSON_GetStringValue(field_kv), alloc);
    if (!field_str.string || !raw_str.string) return NULL;

    return query_node_create(type, field_str, raw_str, (str){0}, alloc);
}
