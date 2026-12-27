/*
 * mutation.c - Swap and inversion mutation.
 * Owner: Student B   Reviewer: Student A
 */
#include "mutation.h"

/* Choose two different positions; i < j afterwards. */
static void two_positions(int n, Rng *rng, int *i, int *j)
{
    int a = rng_int(rng, n);
    int b = rng_int(rng, n - 1);
    if (b >= a) {
        b++;            /* guarantees b != a */
    }
    if (a < b) { *i = a; *j = b; }
    else       { *i = b; *j = a; }
}

void swap_mutation(int *genes, int n, Rng *rng)
{
    int i, j, t;
    if (n < 2) {
        return;
    }
    two_positions(n, rng, &i, &j);
    t = genes[i];
    genes[i] = genes[j];
    genes[j] = t;
}

void inversion_mutation(int *genes, int n, Rng *rng)
{
    int i, j;
    if (n < 2) {
        return;
    }
    two_positions(n, rng, &i, &j);
    while (i < j) {
        int t = genes[i];
        genes[i] = genes[j];
        genes[j] = t;
        i++;
        j--;
    }
}

int maybe_mutate(int *genes, int n, MutationOperator op, double prob, Rng *rng)
{
    if (rng_double(rng) >= prob) {
        return 0;       /* prob = 0 never mutates, prob = 1 always does */
    }
    if (op == MUT_INVERSION) {
        inversion_mutation(genes, n, rng);
    } else {
        swap_mutation(genes, n, rng);
    }
    return 1;
}