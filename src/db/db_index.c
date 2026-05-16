#include "db_index.h"
#include "../segment/seg_serializer.h"
#include "../query/query_worker.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// ============================================================================
// Heartbeat
// ============================================================================

static void* db_index_heartbeat_func(void* arg) {
    db_index* idx = (db_index*)arg;

    while (idx->heartbeat_running) {
        struct timespec ts;
        ts.tv_sec  = idx->heartbeat_interval_ms / 1000;
        ts.tv_nsec = (idx->heartbeat_interval_ms % 1000) * 1000000L;
        nanosleep(&ts, NULL);
        if (!idx->heartbeat_running) break;

        // compact queue if it grew from a spike and has since drained
        locked_queue_compact(idx->index_queue);

        // scan workers for idle detection
        bool any_idle = false;
        for (int32_t i = 0; i < idx->index_workers->size; i++) {
            ingest_worker* w = (ingest_worker*)vec_std_get(idx->index_workers, i);
            if (!__sync_lock_test_and_set(&w->did_work, false)) {
                any_idle = true;
            }
        }

        if (any_idle && idx->index_workers->size > 0) {
            idx->idle_index_tally++;
        } else {
            idx->idle_index_tally = 0;
        }

        // spawn: zero workers + non-empty queue, or all busy + queue > threshold + under cap
        uint32_t qsize = locked_queue_size(idx->index_queue);
        uint32_t wcount = (uint32_t)idx->index_workers->size;

        if (wcount == 0 && qsize > 0) {
            ingest_worker* w = ingest_worker_create(idx, idx->next_index_worker_id++,
                                                    idx->index_worker_flush_threshold);
            if (w) {
                vec_std_append(idx->index_workers, w);
                ingest_worker_start(w);
            }
        } else if (!any_idle && qsize > idx->index_spawn_queue_threshold
                   && wcount < idx->max_index_workers) {
            ingest_worker* w = ingest_worker_create(idx, idx->next_index_worker_id++,
                                                    idx->index_worker_flush_threshold);
            if (w) {
                vec_std_append(idx->index_workers, w);
                ingest_worker_start(w);
            }
        }

        // reap one idle worker if tally exceeds threshold
        if (idx->index_workers->size > 0) {
            uint32_t kill_threshold = idx->idle_index_kill_base / (uint32_t)idx->index_workers->size;
            if (kill_threshold == 0) kill_threshold = 1;

            if (idx->idle_index_tally >= kill_threshold) {
                int32_t last = idx->index_workers->size - 1;
                ingest_worker* w = (ingest_worker*)vec_std_get(idx->index_workers, last);
                vec_std_delete(idx->index_workers, last);
                ingest_worker_stop(w);
                ingest_worker_destroy(w);
                idx->idle_index_tally = 0;
            }
        }
    }

    return NULL;
}

// ============================================================================
// Construction / Destruction
// ============================================================================

db_index* db_index_create(uint32_t field_map_size, uint32_t index_worker_count,
                          uint32_t query_worker_count) {
    db_index* idx = malloc(sizeof(db_index));
    if (!idx) return NULL;

    idx->index_queue = locked_queue_create(64);
    if (!idx->index_queue) { free(idx); return NULL; }

    idx->query_queue = locked_queue_create(64);
    if (!idx->query_queue) {
        locked_queue_destroy(idx->index_queue);
        free(idx);
        return NULL;
    }

    idx->segments = vec_std_create(4);
    if (!idx->segments) {
        locked_queue_destroy(idx->query_queue);
        locked_queue_destroy(idx->index_queue);
        free(idx);
        return NULL;
    }

    idx->index_workers = vec_std_create((int32_t)index_worker_count);
    if (!idx->index_workers) {
        vec_std_free_shallow(idx->segments);
        locked_queue_destroy(idx->query_queue);
        locked_queue_destroy(idx->index_queue);
        free(idx);
        return NULL;
    }

    idx->query_workers = vec_std_create((int32_t)query_worker_count);
    if (!idx->query_workers) {
        vec_std_free_shallow(idx->index_workers);
        vec_std_free_shallow(idx->segments);
        locked_queue_destroy(idx->query_queue);
        locked_queue_destroy(idx->index_queue);
        free(idx);
        return NULL;
    }

    pthread_mutex_init(&idx->segment_lock, NULL);
    idx->field_map_size = field_map_size;
    idx->index_worker_flush_threshold = 1000;
    idx->max_index_workers = index_worker_count * 4;
    idx->index_spawn_queue_threshold = 64;

    // Indexing workers
    for (uint32_t i = 0; i < index_worker_count; i++) {
        ingest_worker* worker = ingest_worker_create(idx, i, idx->index_worker_flush_threshold);
        if (!worker) continue;
        vec_std_append(idx->index_workers, worker);
        ingest_worker_start(worker);
    }

    // Query workers
    for (uint32_t i = 0; i < query_worker_count; i++) {
        query_worker* qw = query_worker_create(idx, i);
        if (!qw) continue;
        vec_std_append(idx->query_workers, qw);
        query_worker_start(qw);
    }

    idx->heartbeat_interval_ms = 5000;
    idx->heartbeat_running = true;
    idx->idle_index_tally = 0;
    idx->idle_index_kill_base = 12;
    idx->next_index_worker_id = index_worker_count;
    idx->next_query_worker_id = query_worker_count;
    pthread_create(&idx->heartbeat_thread, NULL, db_index_heartbeat_func, idx);

    return idx;
}

static void stop_and_destroy_ingest_worker(void* w) {
    ingest_worker* worker = (ingest_worker*)w;
    ingest_worker_stop(worker);
    ingest_worker_destroy(worker);
}

static void stop_and_destroy_query_worker(void* w) {
    query_worker* worker = (query_worker*)w;
    query_worker_stop(worker);
    query_worker_destroy(worker);
}

static void db_index_destroy_segment(void* segment) {
    mapped_segment* ms = (mapped_segment*)segment;
    seg_serializer_unmap(ms->data, ms->size);
    remove(ms->path);
    free(ms->path);
    free(ms);
}

void db_index_destroy(db_index* idx) {
    if (!idx) return;

    idx->heartbeat_running = false;
    pthread_join(idx->heartbeat_thread, NULL);

    vec_std_free_deep(idx->query_workers, stop_and_destroy_query_worker);
    locked_queue_destroy(idx->query_queue);
    vec_std_free_deep(idx->index_workers, stop_and_destroy_ingest_worker);
    locked_queue_destroy(idx->index_queue);
    vec_std_free_deep(idx->segments, db_index_destroy_segment);
    pthread_mutex_destroy(&idx->segment_lock);
    free(idx);
}

// ============================================================================
// Document ingestion
// ============================================================================

void db_index_add_document(db_index* idx, char* json) {
    locked_queue_push(idx->index_queue, json);
}

// ============================================================================
// Segment access
// ============================================================================

uint32_t db_index_segment_count(db_index* idx) {
    if (!idx) return 0;
    return (uint32_t)idx->segments->size;
}

const uint8_t* db_index_get_segment(db_index* idx, uint32_t segment_index) {
    if (!idx || segment_index >= (uint32_t)idx->segments->size) return NULL;
    mapped_segment* ms = (mapped_segment*)vec_std_get(idx->segments, segment_index);
    return ms->data;
}

// ============================================================================
// Query
// ============================================================================

query_result* db_index_search(db_index* idx, const char* query_json) {
    if (!idx || !query_json) return NULL;

    query_request* req = query_request_create(query_json);
    if (!req) return NULL;

    locked_queue_push(idx->query_queue, req);

    // Block until worker delivers result
    pthread_mutex_lock(&req->lock);
    while (!req->done) {
        pthread_cond_wait(&req->cond, &req->lock);
    }
    pthread_mutex_unlock(&req->lock);

    query_result* result = req->result;
    query_request_destroy(req);
    return result;
}
