/*
 * experiment.h - Batch experiment mode.
 *
 * Runs every method (GA configurations and/or random search) for every
 * board size and every repetition, and writes:
 *   <prefix>_runs.csv         one row per run (seed, settings, outcome)
 *   <prefix>_summary.csv      success rate, means, standard deviations
 *   <prefix>_convergence.csv  mean best conflicts per generation
 *   <prefix>_settings.txt     the complete experiment configuration
 *   <prefix>_logs/            one generation log per GA run (optional)
 *
 * Seed rule: repetition r (0-based) uses seed = base_seed + r, for every
 * method and every board size, so all methods see the same seeds.
 * Owner: Student B   Reviewer: Student A
 */
#ifndef EXPERIMENT_H
#define EXPERIMENT_H

#include <stdint.h>
#include "config.h"

#define EXP_MAX_SIZES   16
#define EXP_MAX_METHODS 8

typedef struct {
    char name[32];       /* e.g. "A", "B", "random"            */
    int is_random;       /* 1 = random-search baseline         */
    GAConfig cfg;        /* GA settings (n, budget, seed are set per run) */
} ExperimentMethod;

typedef struct {
    int sizes[EXP_MAX_SIZES];
    long budgets[EXP_MAX_SIZES];   /* evaluation budget for each size */
    int num_sizes;
    int repetitions;
    uint64_t base_seed;
    ExperimentMethod methods[EXP_MAX_METHODS];
    int num_methods;
    char output_prefix[256];
    int write_logs;                /* 1 = write per-run generation logs */
} ExperimentSpec;

/* Fill spec with the experiment required by the assignment:
 * configurations A-D + random search, N = 4, 8, 16, 32, 10 seeds. */
void experiment_required_spec(ExperimentSpec *spec);

/* Run the experiment. Returns 0 on success, -1 on a file/memory error. */
int experiment_run(const ExperimentSpec *spec);

/* Statistics helpers (also used by the tests). values may be reordered
 * by median. Return 0.0 when count is too small. */
double stats_mean(const double *values, int count);
double stats_sd(const double *values, int count);   /* sample SD (n-1) */
double stats_median(double *values, int count);

#endif