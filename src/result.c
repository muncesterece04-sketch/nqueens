/*
 * result.c - Outcome of one search run and console display.
 * Owner: both students (agreed interface)
 */
#include "result.h"

#include <stdlib.h>

void result_init(RunResult *r)
{
    r->found = 0;
    r->reason = TERM_ERROR;
    r->n = 0;
    r->best_genes = NULL;
    r->best_conflicts = -1;
    r->generations = 0;
    r->evaluations = 0;
    r->elapsed_sec = 0.0;
    config_default(&r->config);
}

void result_free(RunResult *r)
{
    free(r->best_genes);
    r->best_genes = NULL;
}

const char *termination_name(TerminationReason t)
{
    switch (t) {
    case TERM_SOLUTION_FOUND:     return "solution_found";
    case TERM_GENERATION_LIMIT:   return "generation_limit";
    case TERM_EVALUATION_BUDGET:  return "evaluation_budget";
    case TERM_NO_SOLUTION_EXISTS: return "no_solution_exists";
    case TERM_ERROR:              return "error";
    }
    return "unknown";
}

void print_board(FILE *out, const int *genes, int n)
{
    int row, col;
    if (n <= 20) {
        for (row = 0; row < n; row++) {
            fprintf(out, "  ");
            for (col = 0; col < n; col++) {
                fprintf(out, "%c ", genes[col] == row ? 'Q' : '.');
            }
            fprintf(out, "\n");
        }
    } else {
        fprintf(out, "  Queen positions (column,row):\n  ");
        for (col = 0; col < n; col++) {
            fprintf(out, "(%d,%d)%s", col, genes[col],
                    (col + 1) % 8 == 0 ? "\n  " : " ");
        }
        fprintf(out, "\n");
    }
}

void result_print(FILE *out, const RunResult *r, const char *method_name,
                  int show_ga_settings)
{
    int i;
    fprintf(out, "\n===== %s result =====\n", method_name);
    if (show_ga_settings) {
        config_print(out, &r->config);
    } else {
        fprintf(out, "  Board size (N)        : %d\n", r->config.n);
        fprintf(out, "  Max fitness evals     : %ld\n", r->config.max_evaluations);
        fprintf(out, "  Random seed           : %llu\n",
                (unsigned long long)r->config.seed);
    }

    if (r->reason == TERM_NO_SOLUTION_EXISTS) {
        fprintf(out, "\nN = %d has no solution (known result for N = 2 and N = 3).\n"
                     "No search was run.\n", r->n);
        return;
    }

    if (r->found) {
        fprintf(out, "\nOutcome               : VALID SOLUTION FOUND (independently validated)\n");
    } else {
        fprintf(out, "\nOutcome               : UNSUCCESSFUL SEARCH under the specified limits\n"
                     "                        (this does NOT prove that no solution exists)\n");
    }
    fprintf(out, "Termination reason    : %s\n", termination_name(r->reason));
    fprintf(out, "Best conflict count   : %d\n", r->best_conflicts);
    fprintf(out, "Generations completed : %d\n", r->generations);
    fprintf(out, "Fitness evaluations   : %ld\n", r->evaluations);
    fprintf(out, "Elapsed time          : %.4f s\n", r->elapsed_sec);

    if (r->best_genes != NULL) {
        fprintf(out, "Best chromosome       : [");
        for (i = 0; i < r->n; i++) {
            fprintf(out, "%d%s", r->best_genes[i], i + 1 < r->n ? ", " : "");
        }
        fprintf(out, "]\n");
        print_board(out, r->best_genes, r->n);
    }
}