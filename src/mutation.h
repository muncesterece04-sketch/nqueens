/*
 * mutation.h - Swap and inversion mutation. Both keep the permutation valid.
 *
 * Swap:      choose two DIFFERENT positions i != j uniformly, swap them.
 * Inversion: choose two different positions, let i < j, reverse genes[i..j].
 * Mutation probability is applied once per offspring (see ga.c).
 * Owner: Student B   Reviewer: Student A
 */
#ifndef MUTATION_H
#define MUTATION_H

#include "config.h"
#include "rng.h"

void swap_mutation(int *genes, int n, Rng *rng);
void inversion_mutation(int *genes, int n, Rng *rng);

/* With probability 'prob' apply the chosen operator. Returns 1 if the
 * chromosome was mutated, 0 otherwise. */
int  maybe_mutate(int *genes, int n, MutationOperator op, double prob, Rng *rng);

#endif