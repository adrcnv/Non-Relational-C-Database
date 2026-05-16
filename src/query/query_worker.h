#ifndef QUERY_WORKER_H
#define QUERY_WORKER_H

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#include "seg_reader.h"

// Forward declaration to avoid circular include
struct db_index;

// ---- Query request: synchronous request/response envelope ----

typedef struct query_request query_request;
struct query_request {
    char*           query_json;     // owned copy of query DSL
    query_result*   result;         // worker writes here, caller takes ownership
    pthread_mutex_t lock;
    pthread_cond_t  cond;
    bool            done;
};

query_request*  query_request_create(const char* query_json);
void            query_request_destroy(query_request* req);

// ---- Query worker: thread that drives seg_reader ----

typedef struct query_worker query_worker;
struct query_worker {
    pthread_t        thread_handle;
    bool             running;
    seg_reader*      reader;
    struct db_index* idx;           // not owned
    uint32_t         worker_id;
};

query_worker*   query_worker_create(struct db_index* idx, uint32_t worker_id);
void            query_worker_start(query_worker* worker);
void            query_worker_stop(query_worker* worker);
void            query_worker_destroy(query_worker* worker);

#endif
