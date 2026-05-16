#ifndef INGEST_WORKER_H
#define INGEST_WORKER_H

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#include "../utils/utils.h"
#include "../utils/locked_queue.h"
#include "seg_writer.h"

// ---- Ingest worker (owns a seg_writer, pops from shared queue) ----

// Forward declaration to avoid circular include
struct db_index;

typedef struct ingest_worker ingest_worker;
struct ingest_worker {
    pthread_t        thread_handle;
    bool             running;
    seg_writer*      writer;
    struct db_index* idx;               // not owned by ingest worker
    uint32_t         flush_threshold;  // doc count before bake+flush
    uint32_t         worker_id;
    uint32_t         flush_count;      // number of segments flushed
    bool             did_work;         // set by worker, cleared by heartbeat
};

ingest_worker* ingest_worker_create(struct db_index* idx, uint32_t worker_id, uint32_t flush_threshold);
void ingest_worker_start(ingest_worker* worker);
void ingest_worker_stop(ingest_worker* worker);
void ingest_worker_destroy(ingest_worker* worker);

#endif
