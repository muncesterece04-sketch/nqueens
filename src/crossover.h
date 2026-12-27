/*
 * crossover.h - Order crossover (OX). Children are always permutations.
 *
 * Worked example (N = 8, cut points a = 2, b = 4):
 *   parent1 = [0 1 2 3 4 5 6 7]
 *   parent2 = [3 7 5 1 6 0 2 4]
 *   1) Copy parent1[2..4] = [2 3 4] into the child at positions 2..4.
 *   2) Read parent2 starting after b (index 5, wrapping around):
 *      0 2 4 3 7 5 1 6  -> skip 2,3,4 (already used) -> 0 7 5 1 6
 *   3) Write these into the empty child positions starting after b:
 *      positions 5,6,7,0,1
 *   child = [1 6 2 3 4 0 7 5]
 * Owner: Student B   Reviewer: Student A
 */
#ifndef CROSSOVER_H
#define CROSSOVER_H

#include "rng.h"

/* Deterministic OX with given cut points 0 <= a <= b < n. */
void order_crossover_cuts(const int *p1, const int *p2, int *child,
                          int n, int a, int b);

/* OX with random cut points; produces two children (roles swapped). */
void order_crossover(const int *p1, const int *p2, int *child1, int *child2,
                     int n, Rng *rng);

#endif