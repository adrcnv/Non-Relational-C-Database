#ifndef LOCKED_QUEUE_H
#define LOCKED_QUEUE_H

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct locked_queue locked_queue;
struct locked_queue {
    void**          items;
    uint32_t        capacity;
    uint32_t        head;       // index of first element
    uint32_t        tail;       // index of next write slot
    uint32_t        size;
    pthread_mutex_t lock;
    pthread_cond_t  not_empty;
};

locked_queue* locked_queue_create(uint32_t initial_capacity);
void     locked_queue_push(locked_queue* queue, void* item);
void*    locked_queue_pop_wait(locked_queue* queue, bool* running);
uint32_t locked_queue_size(locked_queue* queue);
void     locked_queue_compact(locked_queue* queue);
void     locked_queue_signal_all(locked_queue* queue);
void     locked_queue_destroy(locked_queue* queue);

#endif
