/*
 * population.h - A collection of individuals.
 * Owner: Student A   Reviewer: Student B
 */
#ifndef POPULATION_H
#define POPULATION_H

#include "individual.h"

typedef struct {
    Individual *members; /* array of 'capacity' individuals            */
    int capacity;        /* how many individuals were allocated        */
    int size;            /* how many are currently filled and evaluated */
    int n;               /* board size                                 */
} Population;

/* Allocate a population of 'capacity' individuals of board size n.
 * size starts at 0. Returns 0 on success, -1 on allocation failure
 * (anything partially allocated is released). */
int  population_create(Population *pop, int capacity, int n);

/* Release every individual and the array itself. */
void population_free(Population *pop);

/* Indices of the best individuals: fills order[0..size-1] so that
 * members[order[0]] has the fewest conflicts. Ties are broken by index,
 * so the result is deterministic. */
void population_sort_order(const Population *pop, int *order);

/* Statistics over the filled members. */
void population_stats(const Population *pop, int *best, double *avg, int *worst);

#endif