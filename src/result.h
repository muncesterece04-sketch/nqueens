/*
 * result.h - Outcome of one search run (GA or random search).
 * Owner: both students (agreed interface)
 */
#ifndef RESULT_H
#define RESULT_H

#include <stdio.h>
#include "config.h"

typedef enum {
    TERM_SOLUTION_FOUND = 0,
    TERM_GENERATION_LIMIT,
    TERM_EVALUATION_BUDGET,
    TERM_NO_SOLUTION_EXISTS,   /* N = 2 or N = 3 */
    TERM_ERROR
} TerminationReason;

typedef struct {
    int found;                 /* 1 = validated solution found           */
    TerminationReason reason;
    int n;
    int *best_genes;           /* best chromosome found (owned, may be NULL) */
    int best_conflicts;
    int generations;           /* generations completed after generation 0 */
    long evaluations;          /* fitness evaluations performed          */
    double elapsed_sec;
    GAConfig config;           /* settings and seed used                 */
} RunResult;

void result_init(RunResult *r);
void result_free(RunResult *r);

const char *termination_name(TerminationReason t);

/* Print a full report of the run (configuration, outcome, board).
 * show_ga_settings = 0 prints only N, budget and seed (random search). */
void result_print(FILE *out, const RunResult *r, const char *method_name,
                  int show_ga_settings);

/* Print a board: a grid for N <= 20, otherwise a coordinate list. */
void print_board(FILE *out, const int *genes, int n);

#endif