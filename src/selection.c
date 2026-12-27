/*
 * selection.c - Parent selection: tournament and linear rank-based.
 * Owner: Student A   Reviewer: Student B
 */
#include "selection.h"

#include <stdlib.h>

int selection_create(SelectionContext *ctx, int capacity)
{
    ctx->count = 0;
    ctx->order = malloc((size_t)capacity * sizeof(int));
    return ctx->order == NULL ? -1 : 0;
}

void selection_free(SelectionContext *ctx)
{
    free(ctx->order);
    ctx->order = NULL;
    ctx->count = 0;
}

void selection_prepare(SelectionContext *ctx, const Population *pop)
{
    population_sort_order(pop, ctx->order);
    ctx->count = pop->size;
}

int select_tournament(const Population *pop, int tournament_size, Rng *rng)
{
    /* Pick 'tournament_size' random individuals (with replacement) and
     * keep the one with the fewest conflicts. Weak individuals can still
     * win when only weak ones are drawn. */
    int k;
    int best = rng_int(rng, pop->size);
    for (k = 1; k < tournament_size; k++) {
        int c = rng_int(rng, pop->size);
        if (pop->members[c].conflicts < pop->members[best].conflicts) {
            best = c;
        }
    }
    return best;
}

double rank_probability(int r, int P)
{
    double total = (double)P * (double)(P + 1) / 2.0;
    return (double)(P - r) / total;
}

int select_rank(const SelectionContext *ctx, Rng *rng)
{
    /* Draw a number in [0, total) and walk the weights P, P-1, ..., 1. */
    int P = ctx->count;
    long total = (long)P * (P + 1) / 2;
    long target = (long)(rng_double(rng) * (double)total);
    long cumulative = 0;
    int r;
    for (r = 0; r < P; r++) {
        cumulative += P - r;
        if (target < cumulative) {
            return ctx->order[r];
        }
    }
    return ctx->order[P - 1];
}

int select_parent(const GAConfig *cfg, const Population *pop,
                  const SelectionContext *ctx, Rng *rng)
{
    if (cfg->selection == SEL_RANK) {
        return select_rank(ctx, rng);
    }
    return select_tournament(pop, cfg->tournament_size, rng);
}