/*
 * random_search.h - Random-search baseline.
 *
 * Repeats: generate a random permutation, evaluate it, keep the best,
 * until a solution is found or the evaluation budget is used up.
 * Uses the same representation, fitness and validator as the GA.
 * Owner: both students
 */
#ifndef RANDOM_SEARCH_H
#define RANDOM_SEARCH_H

#include <stdint.h>
#include "result.h"

/* Returns 0 on success, -1 on invalid input or out of memory.
 * The caller must call result_free(out). */
int random_search_run(int n, long max_evaluations, uint64_t seed, RunResult *out);

#endif