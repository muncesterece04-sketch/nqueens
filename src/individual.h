/*
 * individual.h - Chromosome representation and fitness (conflict count).
 *
 * Representation: genes[column] = row. A valid chromosome is a permutation
 * of 0..n-1, so rows and columns never clash; only diagonals can.
 * Owner: Student A   Reviewer: Student B
 */
#ifndef INDIVIDUAL_H
#define INDIVIDUAL_H

#include "rng.h"

typedef struct {
    int n;          /* board size                                  */
    int *genes;     /* dynamically allocated, length n             */
    int conflicts;  /* number of diagonal conflicts (lower = better)*/
} Individual;

/* Allocate genes for an individual. Returns 0 on success, -1 on failure. */
int  individual_init(Individual *ind, int n);

/* Release the gene memory. Safe to call on an already freed individual. */
void individual_free(Individual *ind);

/* Deep copy: dst gets its OWN copy of the genes (no shared memory).
 * dst must already be initialised with the same n. */
void individual_copy(Individual *dst, const Individual *src);

/* Fill genes with a random permutation (Fisher-Yates shuffle). */
void individual_randomize(Individual *ind, Rng *rng);

/* Count conflicting pairs i < j where |g[i]-g[j]| == |i-j|. */
int  count_conflicts(const int *genes, int n);

/* Recalculate ind->conflicts from the genes and return it. */
int  individual_evaluate(Individual *ind);

/* Returns 1 if genes contain each value 0..n-1 exactly once, else 0. */
int  is_permutation(const int *genes, int n);

#endif