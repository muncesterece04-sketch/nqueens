/*
 * ga.h - Genetic algorithm main loop (generational replacement + elitism).
 *
 * Counting rules (documented for the report):
 *  - Every call of the fitness function counts as one evaluation:
 *    the initial population and every new child. Elites are copied with
 *    their stored fitness and are NOT re-evaluated.
 *  - The run stops immediately when a child with 0 conflicts appears,
 *    or when the evaluation budget is reached (it is never exceeded),
 *    or after max_generations generations.
 *  - "generations" = number of generations created after generation 0.
 *    A generation interrupted by a solution/budget still counts.
 * Owner: Student B   Reviewer: Student A
 */
#ifndef GA_H
#define GA_H

#include "config.h"
#include "individual.h"
#include "result.h"
#include "rng.h"

typedef struct {
    int generation;        /* 0 = initial population                 */
    int best;              /* best conflict count in this generation */
    double average;
    int worst;
    long evaluations;      /* cumulative evaluations so far          */
    int members;           /* individuals in this generation (can be
                              fewer than the population size when the
                              run stopped in the middle of it)       */
} GenStats;

/* Called once per generation; may be NULL. */
typedef void (*GenerationCallback)(const GenStats *stats, void *user_data);

/* Run the GA. Returns 0 on success (the run itself may still be
 * unsuccessful - see out->found), -1 on invalid config / out of memory.
 * The caller must call result_free(out) afterwards. */
int ga_run(const GAConfig *cfg, RunResult *out,
           GenerationCallback callback, void *user_data);

/* Create two children from two parents: OX crossover with probability
 * cfg->crossover_prob (otherwise plain copies), then mutation with
 * probability cfg->mutation_prob for each child. Fitness is NOT computed. */
void ga_make_children(const GAConfig *cfg, const Individual *p1,
                      const Individual *p2, Individual *c1, Individual *c2,
                      Rng *rng);

#endif