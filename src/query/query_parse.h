#ifndef QUERY_PARSE_H
#define QUERY_PARSE_H

#include "query_node.h"

#define CLAUSE_PARSE_MUST       0
#define CLAUSE_PARSE_SHOULD     1
#define CLAUSE_PARSE_MUST_NOT   2

query_node* parse_query(char* string_content, allocator* alloc);

#endif
