#include "rand_dispenser.h"

static void rng_init_impl(void)
{
    uint64_t seed = (uint64_t)time(NULL) ^ (uint64_t)getpid();
    if (seed == 0) {
        seed = 0x853c49e6748fea9bULL;
    }
    rng_state = seed;
}

void rng_init(void)
{
    (void)pthread_once(&rng_once, rng_init_impl);
}

uint64_t rng_next(void)
{
    rng_init();

    pthread_mutex_lock(&rng_mutex);

    rng_state = rng_state * 6364136223846793005ULL + 1442695040888963407ULL;
    uint64_t result = rng_state;

    pthread_mutex_unlock(&rng_mutex);

    return result;
}
