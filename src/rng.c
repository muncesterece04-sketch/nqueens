/*
 * rng.c - SplitMix64 pseudo-random number generator.
 * Owner: Student A   Reviewer: Student B
 */
#include "rng.h"

void rng_seed(Rng *rng, uint64_t seed)
{
    rng->state = seed;
}

uint64_t rng_next(Rng *rng)
{
    uint64_t z;
    rng->state += 0x9E3779B97F4A7C15ULL;
    z = rng->state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

double rng_double(Rng *rng)
{
    /* Use the top 53 bits to build a double in [0, 1). */
    return (double)(rng_next(rng) >> 11) * (1.0 / 9007199254740992.0);
}

int rng_int(Rng *rng, int upper)
{
    /* Rejection sampling removes modulo bias. */
    uint64_t range = (uint64_t)upper;
    uint64_t limit = UINT64_MAX - (UINT64_MAX % range);
    uint64_t value;
    do {
        value = rng_next(rng);
    } while (value >= limit);
    return (int)(value % range);
}