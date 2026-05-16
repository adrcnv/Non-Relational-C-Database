#include "json_parse.h"
#include <string.h>

char* read_file(const char* filename, allocator* alloc) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        printf("Error opening file: %s\n", filename);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* content = (char*)malloc(length + 1);
    if (content == NULL) {
        printf("Memory allocation failed.\n");
        fclose(file);
        return NULL;
    }

    fread(content, 1, length, file);
    content[length] = '\0';
    fclose(file);

    // Validate UTF-8
    const utf8proc_uint8_t* ptr = (const utf8proc_uint8_t*)content;
    utf8proc_ssize_t remaining = length;
    utf8proc_int32_t codepoint;

    while (remaining > 0) {
        utf8proc_ssize_t size = utf8proc_iterate(ptr, remaining, &codepoint);
        if (size < 0) {
            for (int i = length - 4; i < length; i++) {
                printf("Byte %d: 0x%02x (%c)\n", i, (unsigned char)content[i], content[i]);
            }
            printf("Invalid UTF-8 content \n");
            free(content);
            return NULL;
        }
        ptr += size;
        remaining -= size;
    }

    utf8proc_uint8_t* normalized = NULL;
    utf8proc_ssize_t normalized_length;

    normalized_length = utf8proc_map((const utf8proc_uint8_t*)content, length, &normalized, UTF8PROC_COMPOSE);

    if (normalized_length < 0) {
        printf("Normalization failed: %s\n", utf8proc_errmsg(normalized_length));
        free(content);
        return NULL;
    }

    free(content);

    // Copy normalized result into arena
    char* result = ALLOC(alloc, normalized_length + 1);
    if (!result) {
        free(normalized);
        return NULL;
    }
    memcpy(result, normalized, normalized_length + 1);
    free(normalized);

    return result;
}
