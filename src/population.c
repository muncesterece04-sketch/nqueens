/*
 * population.c - A collection of individuals.
 * Owner: Student A   Reviewer: Student B
 */
#include "population.h"

#include <stdlib.h>

int population_create(Population *pop, int capacity, int n)
{
    int i;
    pop->members = malloc((size_t)capacity * sizeof(Individual));
    pop->capacity = 0;
    pop->size = 0;
    pop->n = n;
    if (pop->members == NULL) {
        return -1;
    }
    for (i = 0; i < capacity; i++) {
        if (individual_init(&pop->members[i], n) != 0) {
            pop->capacity = i;      /* free only what was allocated */
            population_free(pop);
            return -1;
        }
    }
    pop->capacity = capacity;
    return 0;
}

void population_free(Population *pop)
{
    int i;
    if (pop->members == NULL) {
        return;
    }
    for (i = 0; i < pop->capacity; i++) {
        individual_free(&pop->members[i]);
    }
    free(pop->members);
    pop->members = NULL;
    pop->capacity = 0;
    pop->size = 0;
}

/* qsort cannot receive extra arguments, so we sort small records. */
typedef struct {
    int conflicts;
    int index;
} SortItem;

static int compare_items(const void *a, const void *b)
{
    const SortItem *x = a;
    const SortItem *y = b;
    if (x->conflicts != y->conflicts) {
        return x->conflicts < y->conflicts ? -1 : 1;
    }
    return x->index < y->index ? -1 : (x->index > y->index);
}

void population_sort_order(const Population *pop, int *order)
{
    int i;
    SortItem *items = malloc((size_t)pop->size * sizeof(SortItem));
    if (items == NULL) {
        /* Fallback: unsorted order (still valid indices). */
        for (i = 0; i < pop->size; i++) {
            order[i] = i;
        }
        return;
    }
    for (i = 0; i < pop->size; i++) {
        items[i].conflicts = pop->members[i].conflicts;
        items[i].index = i;
    }
    qsort(items, (size_t)pop->size, sizeof(SortItem), compare_items);
    for (i = 0; i < pop->size; i++) {
        order[i] = items[i].index;
    }
    free(items);
}

void population_stats(const Population *pop, int *best, double *avg, int *worst)
{
    int i;
    long sum = 0;
    *best = pop->members[0].conflicts;
    *worst = pop->members[0].conflicts;
    for (i = 0; i < pop->size; i++) {
        int c = pop->members[i].conflicts;
        sum += c;
        if (c < *best) *best = c;
        if (c > *worst) *worst = c;
    }
    *avg = (double)sum / (double)pop->size;
}