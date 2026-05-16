#ifndef ERRORS_H
#define ERRORS_H

#include <stdio.h>

// Error Categories
#define ERR_MEMORY 1000
#define ERR_IO 2000
#define ERR_PARSE 3000

// Submodules
#define POSTING_LIST 100
#define STORAGE 200
#define TOKENIZATION 300

// Error Severity or Recoverability
#define RECOVERABLE 10
#define NON_RECOVERABLE 20

// Specific Causes
#define ALLOC_FAILURE 1
#define FILE_NOT_FOUND 2
#define MALFORMED_INPUT 3

// Macro to construct error codes
#define MAKE_ERROR(category, submodule, severity, cause) \
    ((category) + (submodule) + (severity) + (cause))

// Error Message Function
const char* get_error_message(int code);

// Throw Error Function
void throw_error(int category, int submodule, int severity, int cause);

#endif // ERROR_HANDLING_H