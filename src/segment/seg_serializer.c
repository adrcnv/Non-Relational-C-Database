#include "seg_serializer.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

static const uint8_t* mmap_file(const char* path, size_t* out_size) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return NULL;

    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) {
        close(fd);
        return NULL;
    }

    size_t size = (size_t)st.st_size;
    const uint8_t* data = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (data == MAP_FAILED) return NULL;

    *out_size = size;
    return data;
}

const uint8_t* seg_serializer_flush(buffer_std* segment, const char* path, size_t* out_size) {
    assert(segment != NULL && "seg_serializer_flush: NULL segment");
    assert(path != NULL && "seg_serializer_flush: NULL path");
    assert(out_size != NULL && "seg_serializer_flush: NULL out_size");

    FILE* f = fopen(path, "wb");
    if (!f) return NULL;

    size_t written = fwrite(segment->data, 1, segment->size, f);
    fclose(f);

    if (written != segment->size) return NULL;

    return mmap_file(path, out_size);
}

const uint8_t* seg_serializer_load(const char* path, size_t* out_size) {
    assert(path != NULL && "seg_serializer_load: NULL path");
    assert(out_size != NULL && "seg_serializer_load: NULL out_size");

    return mmap_file(path, out_size);
}

int seg_serializer_unmap(const uint8_t* data, size_t size) {
    assert(data != NULL && "seg_serializer_unmap: NULL data");
    return munmap((void*)data, size) == 0 ? 1 : 0;
}
