/*
 * experiment.c - Batch experiment mode.
 * Owner: Student B   Reviewer: Student A
 */
#define _POSIX_C_SOURCE 200809L
#include "experiment.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "ga.h"
#include "logger.h"
#include "random_search.h"
#include "result.h"

/* ------------------------------------------------------------------ */
/* Statistics                                                          */
/* ------------------------------------------------------------------ */

double stats_mean(const double *v, int count)
{
    int i;
    double sum = 0.0;
    if (count <= 0) return 0.0;
    for (i = 0; i < count; i++) sum += v[i];
    return sum / count;
}

double stats_sd(const double *v, int count)
{
    int i;
    double m, sum = 0.0;
    if (count <= 1) return 0.0;
    m = stats_mean(v, count);
    for (i = 0; i < count; i++) sum += (v[i] - m) * (v[i] - m);
    return sqrt(sum / (count - 1));
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

double stats_median(double *v, int count)
{
    if (count <= 0) return 0.0;
    qsort(v, (size_t)count, sizeof(double), cmp_double);
    if (count % 2 == 1) return v[count / 2];
    return (v[count / 2 - 1] + v[count / 2]) / 2.0;
}

/* ------------------------------------------------------------------ */
/* Required experiment                                                 */
/* ------------------------------------------------------------------ */

void experiment_required_spec(ExperimentSpec *spec)
{
    GAConfig base;
    memset(spec, 0, sizeof(*spec));

    spec->num_sizes = 4;
    spec->sizes[0] = 4;  spec->budgets[0] = 5000;
    spec->sizes[1] = 8;  spec->budgets[1] = 20000;
    spec->sizes[2] = 16; spec->budgets[2] = 100000;
    spec->sizes[3] = 32; spec->budgets[3] = 300000;
    spec->repetitions = 10;
    spec->base_seed = 1000;
    spec->write_logs = 1;
    strcpy(spec->output_prefix, "results/experiment");

    /* Baseline settings shared by all four configurations. */
    config_default(&base);
    base.population_size = 100;
    base.max_generations = 1000000;   /* budget is the binding limit */
    base.tournament_size = 3;
    base.crossover_prob = 0.9;
    base.mutation_op = MUT_SWAP;
    base.elite_count = 2;

    /* A: tournament, swap, baseline mutation probability */
    strcpy(spec->methods[0].name, "A");
    spec->methods[0].cfg = base;
    spec->methods[0].cfg.selection = SEL_TOURNAMENT;
    spec->methods[0].cfg.mutation_prob = 0.20;

    /* B: rank-based, same mutation as A */
    strcpy(spec->methods[1].name, "B");
    spec->methods[1].cfg = base;
    spec->methods[1].cfg.selection = SEL_RANK;
    spec->methods[1].cfg.mutation_prob = 0.20;

    /* C: tournament, LOWER mutation probability */
    strcpy(spec->methods[2].name, "C");
    spec->methods[2].cfg = base;
    spec->methods[2].cfg.selection = SEL_TOURNAMENT;
    spec->methods[2].cfg.mutation_prob = 0.05;

    /* D: tournament, HIGHER mutation probability */
    strcpy(spec->methods[3].name, "D");
    spec->methods[3].cfg = base;
    spec->methods[3].cfg.selection = SEL_TOURNAMENT;
    spec->methods[3].cfg.mutation_prob = 0.80;

    /* Random-search baseline */
    strcpy(spec->methods[4].name, "random");
    spec->methods[4].is_random = 1;
    spec->methods[4].cfg = base;

    spec->num_methods = 5;
}

/* ------------------------------------------------------------------ */
/* Convergence accumulation                                            */
/* ------------------------------------------------------------------ */

typedef struct {
    FILE *log;          /* per-run log file or NULL      */
    double *sum_best;   /* sum of best conflicts per generation */
    double *sum_avg;
    int *active;        /* runs that reached this generation    */
    int capacity;
} Collector;

static void collect_generation(const GenStats *st, void *user_data)
{
    Collector *c = user_data;
    if (c->log != NULL) {
        log_generation(st, c->log);
    }
    if (st->generation < c->capacity) {
        c->sum_best[st->generation] += st->best;
        c->sum_avg[st->generation] += st->average;
        c->active[st->generation]++;
    }
}

static int make_directory(const char *path)
{
    if (mkdir(path, 0755) == 0 || errno == EEXIST) {
        return 0;
    }
    return -1;
}

static void write_settings(FILE *f, const ExperimentSpec *spec)
{
    int i;
    fprintf(f, "N-Queens experiment settings\n");
    fprintf(f, "Repetitions per method and board size: %d\n", spec->repetitions);
    fprintf(f, "Seed rule: repetition r (0-based) uses seed = %llu + r\n",
            (unsigned long long)spec->base_seed);
    fprintf(f, "Board sizes and evaluation budgets:\n");
    for (i = 0; i < spec->num_sizes; i++) {
        fprintf(f, "  N = %d : %ld fitness evaluations\n",
                spec->sizes[i], spec->budgets[i]);
    }
    for (i = 0; i < spec->num_methods; i++) {
        const ExperimentMethod *m = &spec->methods[i];
        fprintf(f, "\nMethod %s:\n", m->name);
        if (m->is_random) {
            fprintf(f, "  Random search (same budget, same seeds)\n");
        } else {
            config_print(f, &m->cfg);
            fprintf(f, "  (board size, budget and seed are set per run)\n");
        }
    }
}

/* ------------------------------------------------------------------ */
/* Main experiment loop                                                */
/* ------------------------------------------------------------------ */

int experiment_run(const ExperimentSpec *spec)
{
    char path[512];
    FILE *runs = NULL, *summary = NULL, *conv = NULL, *settings = NULL;
    double *evals_ok = NULL, *times = NULL, *conf_fail = NULL;
    int si, mi, r, status = -1;
    int reps = spec->repetitions;

    if (reps < 1 || spec->num_sizes < 1 || spec->num_methods < 1) {
        fprintf(stderr, "Experiment: nothing to run.\n");
        return -1;
    }

    snprintf(path, sizeof(path), "%s_runs.csv", spec->output_prefix);
    runs = fopen(path, "w");
    snprintf(path, sizeof(path), "%s_summary.csv", spec->output_prefix);
    summary = fopen(path, "w");
    snprintf(path, sizeof(path), "%s_convergence.csv", spec->output_prefix);
    conv = fopen(path, "w");
    snprintf(path, sizeof(path), "%s_settings.txt", spec->output_prefix);
    settings = fopen(path, "w");
    if (runs == NULL || summary == NULL || conv == NULL || settings == NULL) {
        fprintf(stderr, "Experiment: cannot create output files with prefix '%s'.\n"
                        "Does the folder exist?\n", spec->output_prefix);
        goto cleanup;
    }
    if (spec->write_logs) {
        snprintf(path, sizeof(path), "%s_logs", spec->output_prefix);
        if (make_directory(path) != 0) {
            fprintf(stderr, "Experiment: cannot create folder '%s'.\n", path);
            goto cleanup;
        }
    }

    evals_ok = malloc((size_t)reps * sizeof(double));
    times = malloc((size_t)reps * sizeof(double));
    conf_fail = malloc((size_t)reps * sizeof(double));
    if (evals_ok == NULL || times == NULL || conf_fail == NULL) {
        fprintf(stderr, "Experiment: out of memory.\n");
        goto cleanup;
    }

    write_settings(settings, spec);
    fprintf(runs, "method,n,repetition,seed,found,termination,evaluations,"
                  "generations,best_conflicts,time_sec,best_chromosome\n");
    fprintf(summary, "method,n,budget,runs,successes,success_rate,"
                     "mean_evals_successful_only,sd_evals_successful_only,"
                     "median_evals_successful_only,mean_time_sec,sd_time_sec,"
                     "mean_best_conflicts_unsuccessful,sd_best_conflicts_unsuccessful\n");
    fprintf(conv, "method,n,generation,runs_still_active,"
                  "mean_best_conflicts_active_runs,mean_avg_conflicts_active_runs\n");

    for (si = 0; si < spec->num_sizes; si++) {
        int n = spec->sizes[si];
        long budget = spec->budgets[si];
        for (mi = 0; mi < spec->num_methods; mi++) {
            const ExperimentMethod *m = &spec->methods[mi];
            Collector col;
            int n_ok = 0, n_fail = 0, g;

            memset(&col, 0, sizeof(col));
            if (!m->is_random) {
                int per_gen = m->cfg.population_size - m->cfg.elite_count;
                col.capacity = (int)(budget / (per_gen > 0 ? per_gen : 1)) + 2;
                if (col.capacity > m->cfg.max_generations + 1) {
                    col.capacity = m->cfg.max_generations + 1;
                }
                col.sum_best = calloc((size_t)col.capacity, sizeof(double));
                col.sum_avg = calloc((size_t)col.capacity, sizeof(double));
                col.active = calloc((size_t)col.capacity, sizeof(int));
                if (col.sum_best == NULL || col.sum_avg == NULL || col.active == NULL) {
                    free(col.sum_best); free(col.sum_avg); free(col.active);
                    fprintf(stderr, "Experiment: out of memory.\n");
                    goto cleanup;
                }
            }

            printf("  N=%-3d method %-7s ", n, m->name);
            fflush(stdout);

            for (r = 0; r < reps; r++) {
                RunResult res;
                uint64_t seed = spec->base_seed + (uint64_t)r;
                int rc, i;

                if (m->is_random) {
                    rc = random_search_run(n, budget, seed, &res);
                } else {
                    GAConfig cfg = m->cfg;
                    cfg.n = n;
                    cfg.max_evaluations = budget;
                    cfg.seed = seed;
                    col.log = NULL;
                    if (spec->write_logs) {
                        snprintf(path, sizeof(path), "%s_logs/%s_N%d_seed%llu.csv",
                                 spec->output_prefix, m->name, n,
                                 (unsigned long long)seed);
                        col.log = log_open(path);
                    }
                    rc = ga_run(&cfg, &res, collect_generation, &col);
                    if (col.log != NULL) {
                        fclose(col.log);
                        col.log = NULL;
                    }
                }
                if (rc != 0) {
                    result_free(&res);
                    fprintf(stderr, "\nExperiment: run failed (N=%d, %s, seed %llu).\n",
                            n, m->name, (unsigned long long)seed);
                    free(col.sum_best); free(col.sum_avg); free(col.active);
                    goto cleanup;
                }

                fprintf(runs, "%s,%d,%d,%llu,%d,%s,%ld,%d,%d,%.6f,\"",
                        m->name, n, r, (unsigned long long)seed, res.found,
                        termination_name(res.reason), res.evaluations,
                        res.generations, res.best_conflicts, res.elapsed_sec);
                for (i = 0; res.best_genes != NULL && i < n; i++) {
                    fprintf(runs, "%d%s", res.best_genes[i], i + 1 < n ? " " : "");
                }
                fprintf(runs, "\"\n");

                times[r] = res.elapsed_sec;
                if (res.found) {
                    evals_ok[n_ok++] = (double)res.evaluations;
                } else {
                    conf_fail[n_fail++] = (double)res.best_conflicts;
                }
                printf("%c", res.found ? '+' : '-');
                fflush(stdout);
                result_free(&res);
            }
            printf("  %d/%d solved\n", n_ok, reps);

            fprintf(summary, "%s,%d,%ld,%d,%d,%.3f,", m->name, n, budget, reps,
                    n_ok, (double)n_ok / reps);
            if (n_ok > 0) {
                fprintf(summary, "%.1f,%.1f,", stats_mean(evals_ok, n_ok),
                        stats_sd(evals_ok, n_ok));
                fprintf(summary, "%.1f,", stats_median(evals_ok, n_ok));
            } else {
                fprintf(summary, "NA,NA,NA,");
            }
            fprintf(summary, "%.6f,%.6f,", stats_mean(times, reps),
                    stats_sd(times, reps));
            if (n_fail > 0) {
                fprintf(summary, "%.2f,%.2f\n", stats_mean(conf_fail, n_fail),
                        stats_sd(conf_fail, n_fail));
            } else {
                fprintf(summary, "NA,NA\n");
            }

            for (g = 0; g < col.capacity; g++) {
                if (col.active[g] > 0) {
                    fprintf(conv, "%s,%d,%d,%d,%.4f,%.4f\n", m->name, n, g,
                            col.active[g], col.sum_best[g] / col.active[g],
                            col.sum_avg[g] / col.active[g]);
                }
            }
            free(col.sum_best);
            free(col.sum_avg);
            free(col.active);
        }
    }
    status = 0;
    printf("\nResults written with prefix '%s'.\n", spec->output_prefix);

cleanup:
    if (runs) fclose(runs);
    if (summary) fclose(summary);
    if (conv) fclose(conv);
    if (settings) fclose(settings);
    free(evals_ok);
    free(times);
    free(conf_fail);
    return status;
}