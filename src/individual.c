/*
 * individual.c - Chromosome representation and fitness (conflict count).
 * Owner: Student A   Reviewer: Student B
 */
#include "individual.h"

#include <stdlib.h>
#include <string.h>

int individual_init(Individual *ind, int n)
{
    ind->n = n;
    ind->conflicts = -1; /* -1 means "not evaluated yet" */
    ind->genes = malloc((size_t)n * sizeof(int));
    if (ind->genes == NULL) {
        ind->n = 0;
        return -1;
    }
    return 0;
}

void individual_free(Individual *ind)
{
    free(ind->genes);
    ind->genes = NULL;
    ind->n = 0;
}

void individual_copy(Individual *dst, const Individual *src)
{
    /* memcpy copies the VALUES, so dst and src never share memory. */
    memcpy(dst->genes, src->genes, (size_t)src->n * sizeof(int));
    dst->n = src->n;
    dst->conflicts = src->conflicts;
}

void individual_randomize(Individual *ind, Rng *rng)
{
    int i;
    for (i = 0; i < ind->n; i++) {
        ind->genes[i] = i;
    }
    /* Fisher-Yates: every permutation is equally likely. */
    for (i = ind->n - 1; i > 0; i--) {
        int j = rng_int(rng, i + 1);
        int tmp = ind->genes[i];
        ind->genes[i] = ind->genes[j];
        ind->genes[j] = tmp;
    }
    ind->conflicts = -1;
}

int count_conflicts(const int *genes, int n)
{
    int i, j, count = 0;
    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            int row_diff = abs(genes[i] - genes[j]);
            int col_diff = j - i;
            if (row_diff == col_diff) {
                count++;
            }
        }
    }
    return count;
}

int individual_evaluate(Individual *ind)
{
    ind->conflicts = count_conflicts(ind->genes, ind->n);
    return ind->conflicts;
}

int is_permutation(const int *genes, int n)
{
    int i, ok = 1;
    char *seen = calloc((size_t)n, 1);
    if (seen == NULL) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (genes[i] < 0 || genes[i] >= n || seen[genes[i]]) {
            ok = 0;
            break;
        }
        seen[genes[i]] = 1;
    }
    free(seen);
    return ok;
}