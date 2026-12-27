/*
 * rng.h - Reproducible pseudo-random number generator.
 *
 * We use our own generator (SplitMix64) instead of rand() so that the same
 * seed produces exactly the same sequence on macOS, Linux and Windows.
 * Owner: Student A   Reviewer: Student B
 */
#ifndef RNG_H
#define RNG_H

#include <stdint.h>

typedef struct {
    uint64_t state;
} Rng;

/* Initialise the generator with a seed. */
void rng_seed(Rng *rng, uint64_t seed);

/* Next raw 64-bit random value. */
uint64_t rng_next(Rng *rng);

/* Uniform double in [0, 1). */
double rng_double(Rng *rng);

/* Uniform integer in [0, upper). upper must be > 0. */
int rng_int(Rng *rng, int upper);

#endif