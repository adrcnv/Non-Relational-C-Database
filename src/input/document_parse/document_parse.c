#include "document_parse.h"
#include "cjson/cJSON.h"
#include <stdio.h>
#include <string.h>

static void parse_attribute(cJSON* attribute, str full_path,
                            allocator* alloc, vec_arena* fields);

// Copies bytes into the arena. Returns an empty str (string == NULL) on failure or NULL input.
static str arena_str_dup(const char* src, allocator* alloc) {
    if (!src) return (str){0};
    size_t len = strlen(src);
    char* dst = ALLOC(alloc, len + 1);
    if (!dst) return (str){0};
    memcpy(dst, src, len + 1);
    return (str){.len = (uint32_t)len, .string = dst};
}

// Joins parent + '.' + child into a fresh arena buffer. Empty str on failure.
static str arena_path_join(str parent, const char* child, allocator* alloc) {
    size_t clen = strlen(child);
    size_t total = parent.len + 1 + clen;
    char* path = ALLOC(alloc, total + 1);
    if (!path) return (str){0};
    memcpy(path, parent.string, parent.len);
    path[parent.len] = '.';
    memcpy(path + parent.len + 1, child, clen);
    path[total] = '\0';
    return (str){.len = (uint32_t)total, .string = path};
}

static void append_field_value(allocator* alloc, vec_arena* fields,
                               str field_path, str raw_text) {
    field_value* fv = ALLOC(alloc, sizeof(field_value));
    if (!fv) return;
    fv->field_path = field_path;
    fv->raw_text = raw_text;
    vec_arena_append(fields, fv);
}

vec_arena* crawl_through_attributes(char* string_content, allocator* alloc) {
    cJSON* root = cJSON_Parse(string_content);
    if (root == NULL) {
        printf("Error parsing JSON.\n");
        return NULL;
    }

    vec_arena* fields = vec_arena_create(16, alloc);
    if (!fields) {
        cJSON_Delete(root);
        return NULL;
    }

    cJSON* attribute_key = NULL;
    cJSON_ArrayForEach(attribute_key, root) {
        str field_path = arena_str_dup(attribute_key->string, alloc);
        if (!field_path.string) break;
        parse_attribute(attribute_key, field_path, alloc, fields);
    }

    cJSON_Delete(root);
    return fields;
}

static void parse_attribute(cJSON* attribute, str full_path,
                            allocator* alloc, vec_arena* fields) {
    if (attribute == NULL) return;

    if (cJSON_IsString(attribute)) {
        str raw_text = arena_str_dup(cJSON_GetStringValue(attribute), alloc);
        if (!raw_text.string) return;
        append_field_value(alloc, fields, full_path, raw_text);

    } else if (cJSON_IsNumber(attribute)) {
        char num_buf[64];
        snprintf(num_buf, sizeof(num_buf), "%lf", attribute->valuedouble);
        str raw_text = arena_str_dup(num_buf, alloc);
        if (!raw_text.string) return;
        append_field_value(alloc, fields, full_path, raw_text);

    } else if (cJSON_IsObject(attribute)) {
        cJSON* child = NULL;
        cJSON_ArrayForEach(child, attribute) {
            str child_path = arena_path_join(full_path, child->string, alloc);
            if (!child_path.string) return;
            parse_attribute(child, child_path, alloc, fields);
        }

    } else if (cJSON_IsArray(attribute)) {
        int index = 0;
        cJSON* child = NULL;
        cJSON_ArrayForEach(child, attribute) {
            char index_str[12];
            snprintf(index_str, sizeof(index_str), "%d", index);
            str child_path = arena_path_join(full_path, index_str, alloc);
            if (!child_path.string) return;
            parse_attribute(child, child_path, alloc, fields);
            index++;
        }
    }
}
