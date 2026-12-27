/*
 * crossover.c - Order crossover (OX).
 * Owner: Student B   Reviewer: Student A
 */
#include "crossover.h"
#include "config.h"

#include <string.h>

void order_crossover_cuts(const int *p1, const int *p2, int *child,
                          int n, int a, int b)
{
    char used[MAX_BOARD_SIZE];
    int i, k, pos;

    memset(used, 0, (size_t)n);

    /* Step 1: copy the middle segment from parent 1. */
    for (i = a; i <= b; i++) {
        child[i] = p1[i];
        used[p1[i]] = 1;
    }

    /* Step 2+3: fill the remaining positions in parent-2 order. */
    pos = (b + 1) % n;
    for (k = 0; k < n; k++) {
        int gene = p2[(b + 1 + k) % n];
        if (!used[gene]) {
            child[pos] = gene;
            used[gene] = 1;
            pos = (pos + 1) % n;
        }
    }
}

void order_crossover(const int *p1, const int *p2, int *child1, int *child2,
                     int n, Rng *rng)
{
    int a = rng_int(rng, n);
    int b = rng_int(rng, n);
    if (a > b) {
        int t = a;
        a = b;
        b = t;
    }
    order_crossover_cuts(p1, p2, child1, n, a, b);
    order_crossover_cuts(p2, p1, child2, n, a, b);
}