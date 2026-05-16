#include "locked_queue.h"

#include <stdlib.h>
#include <string.h>

locked_queue* locked_queue_create(uint32_t initial_capacity) {
    locked_queue* queue = malloc(sizeof(locked_queue));
    if (!queue) return NULL;

    if (initial_capacity == 0) initial_capacity = 16;

    queue->items = malloc(sizeof(void*) * initial_capacity);
    if (!queue->items) { free(queue); return NULL; }

    queue->capacity = initial_capacity;
    queue->head = 0;
    queue->tail = 0;
    queue->size = 0;

    pthread_mutex_init(&queue->lock, NULL);
    pthread_cond_init(&queue->not_empty, NULL);
    return queue;
}

static void locked_queue_grow(locked_queue* queue) {
    uint32_t new_cap = queue->capacity * 2;
    void** new_items = malloc(sizeof(void*) * new_cap);
    if (!new_items) return;

    // unwrap ring into contiguous array
    for (uint32_t i = 0; i < queue->size; i++) {
        new_items[i] = queue->items[(queue->head + i) % queue->capacity];
    }

    free(queue->items);
    queue->items = new_items;
    queue->capacity = new_cap;
    queue->head = 0;
    queue->tail = queue->size;
}

void locked_queue_push(locked_queue* queue, void* item) {
    pthread_mutex_lock(&queue->lock);

    if (queue->size == queue->capacity) {
        locked_queue_grow(queue);
    }

    queue->items[queue->tail] = item;
    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->size++;

    pthread_cond_signal(&queue->not_empty);
    pthread_mutex_unlock(&queue->lock);
}

void* locked_queue_pop_wait(locked_queue* queue, bool* running) {
    pthread_mutex_lock(&queue->lock);

    while (queue->size == 0 && *running) {
        pthread_cond_wait(&queue->not_empty, &queue->lock);
    }

    void* item = NULL;
    if (queue->size > 0) {
        item = queue->items[queue->head];
        queue->head = (queue->head + 1) % queue->capacity;
        queue->size--;
    }

    pthread_mutex_unlock(&queue->lock);
    return item;
}

uint32_t locked_queue_size(locked_queue* queue) {
    pthread_mutex_lock(&queue->lock);
    uint32_t size = queue->size;
    pthread_mutex_unlock(&queue->lock);
    return size;
}

void locked_queue_compact(locked_queue* queue) {
    pthread_mutex_lock(&queue->lock);

    if (queue->capacity > 64 && queue->size < queue->capacity / 4) {
        uint32_t new_cap = (queue->size < 64) ? 64 : queue->size * 2;
        void** new_items = malloc(sizeof(void*) * new_cap);
        if (new_items) {
            for (uint32_t i = 0; i < queue->size; i++) {
                new_items[i] = queue->items[(queue->head + i) % queue->capacity];
            }
            free(queue->items);
            queue->items = new_items;
            queue->capacity = new_cap;
            queue->head = 0;
            queue->tail = queue->size;
        }
    }

    pthread_mutex_unlock(&queue->lock);
}

void locked_queue_signal_all(locked_queue* queue) {
    pthread_cond_broadcast(&queue->not_empty);
}

void locked_queue_destroy(locked_queue* queue) {
    if (!queue) return;
    pthread_mutex_destroy(&queue->lock);
    pthread_cond_destroy(&queue->not_empty);
    free(queue->items);
    free(queue);
}
