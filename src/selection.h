/*
 * selection.h - Parent selection: tournament and linear rank-based.
 *
 * Rank-based selection: individuals are sorted from best to worst.
 * With P individuals the best gets weight P, the next P-1, ..., the worst 1.
 * Selection probability = weight / (P*(P+1)/2). Raw conflict counts are
 * never used as weights.
 * Owner: Student A   Reviewer: Student B
 */
#ifndef SELECTION_H
#define SELECTION_H

#include "config.h"
#include "population.h"
#include "rng.h"

typedef struct {
    int *order;   /* population indices from best to worst */
    int count;
} SelectionContext;

/* Allocate a context large enough for 'capacity' individuals. */
int  selection_create(SelectionContext *ctx, int capacity);
void selection_free(SelectionContext *ctx);

/* Must be called once per generation before selecting (rank needs order). */
void selection_prepare(SelectionContext *ctx, const Population *pop);

/* Return the index of one selected parent. */
int  select_tournament(const Population *pop, int tournament_size, Rng *rng);
int  select_rank(const SelectionContext *ctx, Rng *rng);

/* Dispatch according to the configuration. */
int  select_parent(const GAConfig *cfg, const Population *pop,
                   const SelectionContext *ctx, Rng *rng);

/* Probability that rank position r (0 = best) is chosen, for P individuals. */
double rank_probability(int r, int P);

#endif