/*
 * ui.c - Console menu and safe input reading.
 *
 * All input is read as a whole line with fgets and then parsed with
 * strtol/strtod, so wrong input (letters, empty lines, huge numbers)
 * never crashes the program; the user is simply asked again.
 * Owner: both students
 */
#include "ui.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "experiment.h"
#include "ga.h"
#include "individual.h"
#include "logger.h"
#include "random_search.h"
#include "result.h"
#include "validator.h"

#define LINE_SIZE 4096

/* ------------------------------------------------------------------ */
/* Input helpers. Return 0 on success, -1 on end of input (Ctrl+D).    */
/* ------------------------------------------------------------------ */

static int read_line(const char *prompt, char *buf, size_t size)
{
    size_t len;
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) {
        return -1;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else if (len == size - 1) {
        int ch;   /* line too long: throw away the rest */
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    return 0;
}

static int is_blank(const char *s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r') s++;
    return *s == '\0';
}

/* Parse a long; returns 1 if the whole string is a valid number. */
static int parse_long(const char *s, long *out)
{
    char *end;
    long v;
    errno = 0;
    v = strtol(s, &end, 10);
    if (end == s || errno == ERANGE) return 0;
    while (*end == ' ' || *end == '\t' || *end == '\r') end++;
    if (*end != '\0') return 0;
    *out = v;
    return 1;
}

static int parse_double(const char *s, double *out)
{
    char *end;
    double v;
    errno = 0;
    v = strtod(s, &end);
    if (end == s || errno == ERANGE) return 0;
    while (*end == ' ' || *end == '\t' || *end == '\r') end++;
    if (*end != '\0') return 0;
    *out = v;
    return 1;
}

/* Ask for an integer in [min, max]. An empty line keeps *value
 * when keep_allowed is 1. */
static int ask_long(const char *prompt, long min, long max, long *value,
                    int keep_allowed)
{
    char buf[LINE_SIZE];
    long v;
    for (;;) {
        if (read_line(prompt, buf, sizeof(buf)) != 0) return -1;
        if (keep_allowed && is_blank(buf)) return 0;
        if (parse_long(buf, &v) && v >= min && v <= max) {
            *value = v;
            return 0;
        }
        printf("  Please enter a whole number between %ld and %ld.\n", min, max);
    }
}

static int ask_double(const char *prompt, double min, double max, double *value,
                      int keep_allowed)
{
    char buf[LINE_SIZE];
    double v;
    for (;;) {
        if (read_line(prompt, buf, sizeof(buf)) != 0) return -1;
        if (keep_allowed && is_blank(buf)) return 0;
        if (parse_double(buf, &v) && v >= min && v <= max) {
            *value = v;
            return 0;
        }
        printf("  Please enter a number between %g and %g.\n", min, max);
    }
}

/* Returns 1 for yes, 0 for no, -1 on end of input. */
static int ask_yes_no(const char *prompt)
{
    char buf[LINE_SIZE];
    for (;;) {
        if (read_line(prompt, buf, sizeof(buf)) != 0) return -1;
        if (buf[0] == 'y' || buf[0] == 'Y') return 1;
        if (buf[0] == 'n' || buf[0] == 'N') return 0;
        printf("  Please answer y or n.\n");
    }
}

/* ------------------------------------------------------------------ */
/* Menu actions                                                        */
/* ------------------------------------------------------------------ */

static int edit_config(GAConfig *cfg)
{
    GAConfig tmp = *cfg;
    char prompt[160];
    char err[160];
    long v;
    double d;

    printf("\nPress Enter to keep the value shown in [brackets].\n");

    v = tmp.n;
    snprintf(prompt, sizeof(prompt), "Board size N (%d-%d) [%d]: ",
             MIN_BOARD_SIZE, MAX_BOARD_SIZE, tmp.n);
    if (ask_long(prompt, -1000000, 1000000, &v, 1) != 0) return -1;
    tmp.n = (int)v;

    v = tmp.population_size;
    snprintf(prompt, sizeof(prompt), "Population size [%d]: ", tmp.population_size);
    if (ask_long(prompt, -1000000, 1000000, &v, 1) != 0) return -1;
    tmp.population_size = (int)v;

    v = tmp.max_generations;
    snprintf(prompt, sizeof(prompt), "Maximum generations [%d]: ", tmp.max_generations);
    if (ask_long(prompt, -1000000, 100000000, &v, 1) != 0) return -1;
    tmp.max_generations = (int)v;

    v = tmp.max_evaluations;
    snprintf(prompt, sizeof(prompt), "Fitness-evaluation budget [%ld]: ", tmp.max_evaluations);
    if (ask_long(prompt, -1000000, 2000000000L, &v, 1) != 0) return -1;
    tmp.max_evaluations = v;

    v = tmp.selection;
    snprintf(prompt, sizeof(prompt), "Selection 0=tournament 1=rank [%d]: ", tmp.selection);
    if (ask_long(prompt, 0, 1, &v, 1) != 0) return -1;
    tmp.selection = (SelectionMethod)v;

    if (tmp.selection == SEL_TOURNAMENT) {
        v = tmp.tournament_size;
        snprintf(prompt, sizeof(prompt), "Tournament size [%d]: ", tmp.tournament_size);
        if (ask_long(prompt, -1000000, 1000000, &v, 1) != 0) return -1;
        tmp.tournament_size = (int)v;
    }

    d = tmp.crossover_prob;
    snprintf(prompt, sizeof(prompt), "Crossover probability 0-1 [%.3f]: ", tmp.crossover_prob);
    if (ask_double(prompt, -1e9, 1e9, &d, 1) != 0) return -1;
    tmp.crossover_prob = d;

    v = tmp.mutation_op;
    snprintf(prompt, sizeof(prompt), "Mutation 0=swap 1=inversion [%d]: ", tmp.mutation_op);
    if (ask_long(prompt, 0, 1, &v, 1) != 0) return -1;
    tmp.mutation_op = (MutationOperator)v;

    d = tmp.mutation_prob;
    snprintf(prompt, sizeof(prompt), "Mutation probability per offspring 0-1 [%.3f]: ",
             tmp.mutation_prob);
    if (ask_double(prompt, -1e9, 1e9, &d, 1) != 0) return -1;
    tmp.mutation_prob = d;

    v = tmp.elite_count;
    snprintf(prompt, sizeof(prompt), "Elite individuals [%d]: ", tmp.elite_count);
    if (ask_long(prompt, -1000000, 1000000, &v, 1) != 0) return -1;
    tmp.elite_count = (int)v;

    v = (long)tmp.seed;
    snprintf(prompt, sizeof(prompt), "Random seed [%llu]: ", (unsigned long long)tmp.seed);
    if (ask_long(prompt, 0, 2000000000L, &v, 1) != 0) return -1;
    tmp.seed = (uint64_t)v;

    if (config_validate(&tmp, err, sizeof(err)) != 0) {
        printf("\nInvalid configuration: %s.\nThe previous configuration was kept.\n", err);
        return 0;
    }
    *cfg = tmp;
    printf("\nConfiguration updated.\n");
    return 0;
}

static void explain_special_case(int n)
{
    if (n == 1) {
        printf("N = 1 is trivial: one queen on a 1x1 board is already a solution.\n");
    } else if (n == 2 || n == 3) {
        printf("N = %d has no solution: queens always attack each other.\n", n);
    }
}

/* One run can both write a CSV log and print progress. */
typedef struct {
    FILE *log;
    int interval;
} RunOutput;

static void run_output_callback(const GenStats *st, void *user_data)
{
    RunOutput *o = user_data;
    if (o->log != NULL) {
        log_generation(st, o->log);
    }
    log_console(st, &o->interval);
}

static int action_run_ga(const GAConfig *cfg)
{
    RunResult res;
    RunOutput out;
    char name[LINE_SIZE];
    long interval = 0;
    int answer;

    explain_special_case(cfg->n);
    out.log = NULL;

    answer = ask_yes_no("Save the generation log to a CSV file? (y/n): ");
    if (answer < 0) return -1;
    if (answer == 1) {
        if (read_line("File name (e.g. results/run_log.csv): ", name, sizeof(name)) != 0)
            return -1;
        out.log = log_open(name);
        if (out.log == NULL) {
            printf("Cannot create '%s'. The run continues without a log.\n", name);
        }
    }
    if (ask_long("Show progress every how many generations? (0 = never): ",
                 0, 1000000, &interval, 0) != 0) {
        if (out.log) fclose(out.log);
        return -1;
    }
    out.interval = (int)interval;

    if (ga_run(cfg, &res, run_output_callback, &out) != 0) {
        printf("The genetic algorithm could not run (invalid settings or out of memory).\n");
    } else {
        result_print(stdout, &res, "Genetic algorithm", 1);
    }
    result_free(&res);
    if (out.log != NULL) {
        fclose(out.log);
        printf("Generation log saved to %s\n", name);
    }
    return 0;
}

static void action_run_random(const GAConfig *cfg)
{
    RunResult res;
    explain_special_case(cfg->n);
    printf("Random search with N = %d, budget = %ld, seed = %llu ...\n",
           cfg->n, cfg->max_evaluations, (unsigned long long)cfg->seed);
    if (random_search_run(cfg->n, cfg->max_evaluations, cfg->seed, &res) != 0) {
        printf("Random search could not run (invalid settings or out of memory).\n");
    } else {
        result_print(stdout, &res, "Random search", 0);
    }
    result_free(&res);
}

static int action_validate(void)
{
    char buf[LINE_SIZE];
    long n_long = 0;
    int *genes, n, count = 0;
    char *p, *end;
    ValidationResult vr;

    if (ask_long("Board size N: ", MIN_BOARD_SIZE, MAX_BOARD_SIZE, &n_long, 0) != 0)
        return -1;
    n = (int)n_long;
    printf("Enter %d row numbers separated by spaces (column 0 first), e.g. 1 3 0 2\n", n);
    if (read_line("> ", buf, sizeof(buf)) != 0) return -1;

    genes = malloc((size_t)n * sizeof(int));
    if (genes == NULL) {
        printf("Out of memory.\n");
        return 0;
    }
    p = buf;
    for (;;) {
        long v;
        errno = 0;
        v = strtol(p, &end, 10);
        if (end == p) break;                     /* no more numbers */
        if (errno == ERANGE || v < -1000000 || v > 1000000 || count >= n) {
            count = -1;                          /* too many / too big */
            break;
        }
        genes[count++] = (int)v;
        p = end;
    }
    while (count >= 0 && (*p == ' ' || *p == '\t' || *p == '\r')) p++;
    if (count != n || *p != '\0') {
        printf("Invalid input: exactly %d whole numbers are required.\n", n);
        free(genes);
        return 0;
    }

    vr = validate_solution(genes, n);
    printf("Validator: %s\n", validation_message(vr));
    if (vr == VALID_SOLUTION || vr == INVALID_DIAGONAL) {
        printf("Diagonal conflicts: %d\n", count_conflicts(genes, n));
        print_board(stdout, genes, n);
    }
    free(genes);
    return 0;
}

/* Read a list of board sizes such as "4 8 16 32". */
static int ask_sizes(ExperimentSpec *spec)
{
    char buf[LINE_SIZE];
    for (;;) {
        char *p, *end;
        int ok = 1;
        spec->num_sizes = 0;
        if (read_line("Board sizes separated by spaces (e.g. 4 8 16): ", buf, sizeof(buf)) != 0)
            return -1;
        p = buf;
        for (;;) {
            long v = strtol(p, &end, 10);
            if (end == p) break;
            if (v < 4 || v > MAX_BOARD_SIZE || spec->num_sizes >= EXP_MAX_SIZES) {
                ok = 0;
                break;
            }
            spec->sizes[spec->num_sizes++] = (int)v;
            p = end;
        }
        while (*p == ' ' || *p == '\t' || *p == '\r') p++;
        if (ok && *p == '\0' && spec->num_sizes > 0) return 0;
        printf("  Enter 1-%d board sizes, each between 4 and %d.\n",
               EXP_MAX_SIZES, MAX_BOARD_SIZE);
    }
}

static int action_custom_experiment(const GAConfig *current)
{
    ExperimentSpec spec;
    char prompt[128], buf[LINE_SIZE];
    long v;
    int i, answer, include_random;

    experiment_required_spec(&spec);   /* start from the required settings */

    if (ask_sizes(&spec) != 0) return -1;
    for (i = 0; i < spec.num_sizes; i++) {
        v = 10000;
        snprintf(prompt, sizeof(prompt), "Evaluation budget for N = %d: ", spec.sizes[i]);
        if (ask_long(prompt, 100, 2000000000L, &v, 0) != 0) return -1;
        spec.budgets[i] = v;
    }
    if (ask_long("Repetitions (seeds) per method and size: ", 1, 1000, &v, 0) != 0) return -1;
    spec.repetitions = (int)v;
    if (ask_long("Base seed (repetition r uses base + r): ", 0, 2000000000L, &v, 0) != 0)
        return -1;
    spec.base_seed = (uint64_t)v;

    answer = ask_yes_no("Use the four required configurations A-D? "
                        "(n = use the current configuration only) (y/n): ");
    if (answer < 0) return -1;
    include_random = ask_yes_no("Include the random-search baseline? (y/n): ");
    if (include_random < 0) return -1;

    if (answer == 0) {
        strcpy(spec.methods[0].name, "custom");
        spec.methods[0].is_random = 0;
        spec.methods[0].cfg = *current;
        spec.methods[0].cfg.max_generations = 1000000;
        spec.num_methods = 1;
    } else {
        spec.num_methods = 4;   /* A-D from the required spec */
    }
    if (include_random) {
        strcpy(spec.methods[spec.num_methods].name, "random");
        spec.methods[spec.num_methods].is_random = 1;
        spec.methods[spec.num_methods].cfg = *current;
        spec.num_methods++;
    }
    /* Budget must cover at least one population. */
    for (i = 0; i < spec.num_sizes; i++) {
        if (spec.budgets[i] < spec.methods[0].cfg.population_size) {
            printf("Budget %ld is smaller than the population size (%d).\n",
                   spec.budgets[i], spec.methods[0].cfg.population_size);
            return 0;
        }
    }

    if (read_line("Output prefix (e.g. results/my_experiment): ", buf, sizeof(buf)) != 0)
        return -1;
    if (is_blank(buf) || strlen(buf) >= sizeof(spec.output_prefix)) {
        printf("Invalid prefix.\n");
        return 0;
    }
    strcpy(spec.output_prefix, buf);
    answer = ask_yes_no("Write a generation log for every GA run? (y/n): ");
    if (answer < 0) return -1;
    spec.write_logs = answer;

    printf("\nRunning ('+' = solved, '-' = not solved within the budget)\n");
    experiment_run(&spec);
    return 0;
}

static void print_menu(void)
{
    printf("\n========== N-Queens Genetic Algorithm ==========\n");
    printf(" 1) Show current GA configuration\n");
    printf(" 2) Change GA configuration\n");
    printf(" 3) Run the genetic algorithm\n");
    printf(" 4) Run the random-search baseline\n");
    printf(" 5) Validate a chromosome\n");
    printf(" 6) Run the required experiment (A-D + random, N=4,8,16,32)\n");
    printf(" 7) Run a custom batch experiment\n");
    printf(" 0) Exit\n");
}

int ui_main_menu(void)
{
    GAConfig cfg;
    long choice;
    config_default(&cfg);

    for (;;) {
        int rc = 0;
        print_menu();
        if (ask_long("Choice: ", 0, 7, &choice, 0) != 0) {
            printf("\nEnd of input. Goodbye.\n");
            return 0;
        }
        switch (choice) {
        case 1:
            printf("\nCurrent configuration:\n");
            config_print(stdout, &cfg);
            break;
        case 2:
            rc = edit_config(&cfg);
            break;
        case 3:
            rc = action_run_ga(&cfg);
            break;
        case 4:
            action_run_random(&cfg);
            break;
        case 5:
            rc = action_validate();
            break;
        case 6: {
            ExperimentSpec spec;
            experiment_required_spec(&spec);
            printf("\nRunning the required experiment. This can take a few minutes.\n"
                   "('+' = solved, '-' = not solved within the budget)\n");
            experiment_run(&spec);
            break;
        }
        case 7:
            rc = action_custom_experiment(&cfg);
            break;
        case 0:
            printf("Goodbye.\n");
            return 0;
        default:
            break;
        }
        if (rc != 0) {
            printf("\nEnd of input. Goodbye.\n");
            return 0;
        }
    }
}