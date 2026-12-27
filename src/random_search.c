/*
 * random_search.c - Random-search baseline.
 * Owner: both students
 */
#include "random_search.h"

#include <stdlib.h>
#include <string.h>

#include "individual.h"
#include "rng.h"
#include "timer.h"
#include "validator.h"

int random_search_run(int n, long max_evaluations, uint64_t seed, RunResult *out)
{
    Individual candidate, best;
    Rng rng;
    long evals = 0;
    double start;

    result_init(out);
    out->n = n;
    out->config.n = n;
    out->config.max_evaluations = max_evaluations;
    out->config.seed = seed;

    if (n < MIN_BOARD_SIZE || n > MAX_BOARD_SIZE || max_evaluations < 1) {
        return -1;
    }
    if (n == 2 || n == 3) {
        out->reason = TERM_NO_SOLUTION_EXISTS;
        return 0;
    }
    if (individual_init(&candidate, n) != 0) {
        return -1;
    }
    if (individual_init(&best, n) != 0) {
        individual_free(&candidate);
        return -1;
    }
    best.conflicts = -1;

    rng_seed(&rng, seed);
    start = timer_now();
    while (evals < max_evaluations) {
        individual_randomize(&candidate, &rng);
        individual_evaluate(&candidate);
        evals++;
        if (best.conflicts < 0 || candidate.conflicts < best.conflicts) {
            individual_copy(&best, &candidate);
        }
        if (best.conflicts == 0) {
            break;
        }
    }
    out->elapsed_sec = timer_now() - start;
    out->evaluations = evals;
    out->best_conflicts = best.conflicts;
    out->best_genes = malloc((size_t)n * sizeof(int));
    if (out->best_genes != NULL) {
        memcpy(out->best_genes, best.genes, (size_t)n * sizeof(int));
        if (best.conflicts == 0 &&
            validate_solution(out->best_genes, n) == VALID_SOLUTION) {
            out->found = 1;
            out->reason = TERM_SOLUTION_FOUND;
        } else {
            out->reason = best.conflicts == 0 ? TERM_ERROR : TERM_EVALUATION_BUDGET;
        }
    }
    individual_free(&candidate);
    individual_free(&best);
    return out->best_genes == NULL ? -1 : 0;
}