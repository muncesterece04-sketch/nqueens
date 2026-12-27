/*
 * logger.c - Per-generation progress log in CSV format.
 * Owner: Student B   Reviewer: Student A
 */
#include "logger.h"

FILE *log_open(const char *path)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return NULL;
    }
    fprintf(f, "generation,best_conflicts,average_conflicts,worst_conflicts,"
               "cumulative_evaluations,members\n");
    return f;
}

void log_generation(const GenStats *s, void *user_data)
{
    FILE *f = user_data;
    fprintf(f, "%d,%d,%.4f,%d,%ld,%d\n", s->generation, s->best, s->average,
            s->worst, s->evaluations, s->members);
}

void log_console(const GenStats *s, void *user_data)
{
    int interval = *(const int *)user_data;
    if (interval > 0 && s->generation % interval == 0) {
        printf("  gen %6d | best %3d | avg %8.2f | worst %3d | evals %ld\n",
               s->generation, s->best, s->average, s->worst, s->evaluations);
    }
}