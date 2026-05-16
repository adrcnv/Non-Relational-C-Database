#include "query_worker.h"
#include "../db/db_index.h"

#include <stdlib.h>
#include <string.h>

// ============================================================================
// Query request lifecycle
// ============================================================================

query_request* query_request_create(const char* query_json) {
    query_request* req = malloc(sizeof(query_request));
    if (!req) return NULL;

    req->query_json = strdup(query_json);
    if (!req->query_json) { free(req); return NULL; }

    req->result = NULL;
    req->done = false;
    pthread_mutex_init(&req->lock, NULL);
    pthread_cond_init(&req->cond, NULL);

    return req;
}

void query_request_destroy(query_request* req) {
    if (!req) return;
    free(req->query_json);
    pthread_mutex_destroy(&req->lock);
    pthread_cond_destroy(&req->cond);
    // result ownership transfers to caller — not freed here
    free(req);
}

// ============================================================================
// Worker thread
// ============================================================================

static void* query_worker_func(void* arg) {
    query_worker* worker = (query_worker*)arg;
    locked_queue* queue = worker->idx->query_queue;

    while (worker->running) {
        query_request* req = (query_request*)locked_queue_pop_wait(queue, &worker->running);
        if (!req) continue;

        // Snapshot segment pointers under lock
        pthread_mutex_lock(&worker->idx->segment_lock);
        uint32_t seg_count = (uint32_t)worker->idx->segments->size;
        uint8_t** seg_snapshot = NULL;
        if (seg_count > 0) {
            seg_snapshot = malloc(sizeof(uint8_t*) * seg_count);
            for (uint32_t i = 0; i < seg_count; i++) {
                mapped_segment* ms = (mapped_segment*)vec_std_get(worker->idx->segments, i);
                seg_snapshot[i] = (uint8_t*)ms->data;
            }
        }
        pthread_mutex_unlock(&worker->idx->segment_lock);

        // Execute query against snapshot
        query_result* result = seg_reader_execute(worker->reader, req->query_json,
                                                  seg_snapshot, seg_count);
        free(seg_snapshot);

        // Deliver result and signal caller
        pthread_mutex_lock(&req->lock);
        req->result = result;
        req->done = true;
        pthread_cond_signal(&req->cond);
        pthread_mutex_unlock(&req->lock);
    }

    return NULL;
}

// ============================================================================
// Lifecycle
// ============================================================================

query_worker* query_worker_create(struct db_index* idx, uint32_t worker_id) {
    query_worker* worker = malloc(sizeof(query_worker));
    if (!worker) return NULL;

    worker->running = false;
    worker->idx = idx;
    worker->worker_id = worker_id;
    worker->reader = seg_reader_create();
    if (!worker->reader) { free(worker); return NULL; }

    return worker;
}

void query_worker_start(query_worker* worker) {
    worker->running = true;
    pthread_create(&worker->thread_handle, NULL, query_worker_func, worker);
}

void query_worker_stop(query_worker* worker) {
    worker->running = false;
    locked_queue_signal_all(worker->idx->query_queue);
    pthread_join(worker->thread_handle, NULL);
}

void query_worker_destroy(query_worker* worker) {
    if (!worker) return;
    if (worker->reader) seg_reader_destroy(worker->reader);
    free(worker);
}
