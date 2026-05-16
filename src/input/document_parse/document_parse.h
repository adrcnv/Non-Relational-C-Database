#ifndef DOCUMENT_PARSE_H
#define DOCUMENT_PARSE_H
#include "../../utils/utils.h"
typedef struct field_value field_value;
struct field_value {
    str field_path;   // dot-notation path, arena allocated, null-terminated (see str invariant in utils.h)
    str raw_text;     // raw string value, arena allocated, null-terminated
};

vec_arena* crawl_through_attributes(char* string_content, allocator* alloc);

#endif
