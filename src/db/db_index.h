#ifndef DB_INDEX_H
#define DB_INDEX_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <pthread.h>
#include "../utils/utils.h"
#include "../index/ingest_worker.h"
#include "../segment/segment.h"
#include "../query/seg_reader.h"

typedef struct db_index db_index;
struct db_index {
    // indexing pipeline
    locked_queue*   index_queue;                // shared producer queue, ingest workers pop from this
    vec_std*        index_workers;              // vec_std of ingest_worker*
    uint32_t        next_index_worker_id;       // monotonic worker id counter
    uint32_t        max_index_workers;          // ceiling for auto-spawning
    uint32_t        index_worker_flush_threshold; // doc count before bake+flush (passed to new workers)
    uint32_t        index_spawn_queue_threshold; // queue depth that triggers a spawn when all workers busy
    uint32_t        idle_index_tally;           // consecutive ticks with at least one idle worker
    uint32_t        idle_index_kill_base;       // base tally threshold before reaping (divided by worker count)

    // query pipeline
    locked_queue*   query_queue;               // query_request* items, query workers pop from this
    vec_std*        query_workers;             // vec_std of query_worker*
    uint32_t        next_query_worker_id;      // monotonic worker id counter

    // segments
    vec_std*        segments;       // vec_std of mapped_segment* (mmap'd segments)
    pthread_mutex_t segment_lock;   // protects segments vec
    uint32_t        field_map_size;

    // heartbeat
    pthread_t       heartbeat_thread;
    bool            heartbeat_running;
    uint32_t        heartbeat_interval_ms;
};

// Create index with N indexing workers and M query workers
db_index* db_index_create(uint32_t field_map_size, uint32_t index_worker_count,
                          uint32_t query_worker_count);

// Push a document into the producer queue (non-blocking)
void db_index_add_document(db_index* idx, char* json);

// Number of flushed segments
uint32_t db_index_segment_count(db_index* idx);

// Get a flushed segment's raw bytes by index
const uint8_t* db_index_get_segment(db_index* idx, uint32_t segment_index);

// Synchronous search: pushes query to worker queue, blocks until result
query_result* db_index_search(db_index* idx, const char* query_json);

// Stop all workers, destroy everything
void db_index_destroy(db_index* idx);

#endif
