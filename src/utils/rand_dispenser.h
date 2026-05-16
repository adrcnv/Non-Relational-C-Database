#ifndef RAND_DISPENSER_H
#define RAND_DISPENSER_H


#include <pthread.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t rng_mutex = PTHREAD_MUTEX_INITIALIZER;
static uint64_t rng_state = 0;
static pthread_once_t rng_once = PTHREAD_ONCE_INIT;

static void rng_init_impl(void);
void rng_init(void);
uint64_t rng_next(void);


#endif