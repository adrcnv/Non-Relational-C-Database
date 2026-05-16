#ifndef JSON_PARSE_H
#define JSON_PARSE_H
#include <stdio.h>
#include <stdlib.h>
#include "../../../include/cjson/cJSON.h"
#include "../../../include/utf8proc/utf8proc.h"
#include "../../utils/utils.h"
#include "../../memory alloc/allocator.h"


char* read_file(const char* filename, allocator* alloc);
#endif
