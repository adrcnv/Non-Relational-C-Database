#include "ingest_worker.h"
#include "../db/db_index.h"
#include "../segment/seg_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// Segment submission
// ============================================================================

static void ingest_worker_submit_segment(ingest_worker* worker, const uint8_t* data, size_t size, const char* path) {
    mapped_segment* ms = malloc(sizeof(mapped_segment));
    if (!ms) return;
    ms->data = data;
    ms->size = size;
    ms->path = strdup(path);

    db_index* idx = worker->idx;
    pthread_mutex_lock(&idx->segment_lock);
    vec_std_append(idx->segments, ms);
    pthread_mutex_unlock(&idx->segment_lock);
}

// ============================================================================
// Flush cycle
// ============================================================================

static void ingest_worker_flush(ingest_worker* worker) {
    buffer_std* buf = seg_writer_bake(worker->writer);
    if (!buf) return;

    char path[256];
    snprintf(path, sizeof(path), "segments/worker_%u_seg_%u.seg",
             worker->worker_id, worker->flush_count);

    size_t seg_size = 0;
    const uint8_t* mapped = seg_serializer_flush(buf, path, &seg_size);
    buffer_std_free(buf);

    if (mapped) {
        ingest_worker_submit_segment(worker, mapped, seg_size, path);
        worker->flush_count++;
    }

    seg_writer_reset(worker->writer);
}

// ============================================================================
// Worker thread
// ============================================================================

static void* ingest_worker_func(void* arg) {
    ingest_worker* worker = (ingest_worker*)arg;
    locked_queue* queue = worker->idx->index_queue;

    while (worker->running) {
        char* doc = (char*)locked_queue_pop_wait(queue, &worker->running);
        if (!doc) continue;

        seg_writer_add_document(worker->writer, doc);
        free(doc);
        __sync_lock_test_and_set(&worker->did_work, true);

        if (seg_writer_doc_count(worker->writer) >= worker->flush_threshold) {
            ingest_worker_flush(worker);
        }
    }

    // Flush any remaining accumulated documents on shutdown
    if (seg_writer_doc_count(worker->writer) > 0) {
        ingest_worker_flush(worker);
    }

    return NULL;
}

// ============================================================================
// Lifecycle
// ============================================================================

ingest_worker* ingest_worker_create(struct db_index* idx, uint32_t worker_id, uint32_t flush_threshold) {
    ingest_worker* worker = malloc(sizeof(ingest_worker));
    if (!worker) return NULL;

    worker->running = false;
    worker->idx = idx;
    worker->worker_id = worker_id;
    worker->flush_threshold = flush_threshold;
    worker->flush_count = 0;
    worker->did_work = false;
    worker->writer = seg_writer_create(idx->field_map_size);
    if (!worker->writer) { free(worker); return NULL; }

    return worker;
}

void ingest_worker_start(ingest_worker* worker) {
    worker->running = true;
    pthread_create(&worker->thread_handle, NULL, ingest_worker_func, worker);
}

void ingest_worker_stop(ingest_worker* worker) {
    worker->running = false;
    locked_queue_signal_all(worker->idx->index_queue);
    pthread_join(worker->thread_handle, NULL);
}

void ingest_worker_destroy(ingest_worker* worker) {
    if (!worker) return;
    if (worker->writer) seg_writer_destroy(worker->writer);
    free(worker);
}
