/*
 * test_main.c - Automated correctness tests.
 *
 * Every test prints: ID, purpose, expected result, actual result, PASS/FAIL.
 * The same table is written to tests/test_results.csv for the test document.
 * Build and run with:  make test
 * Owner: both students (each writes tests for the other's module)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "crossover.h"
#include "experiment.h"
#include "ga.h"
#include "individual.h"
#include "mutation.h"
#include "random_search.h"
#include "result.h"
#include "rng.h"
#include "selection.h"
#include "validator.h"

static int g_passed = 0, g_failed = 0;
static FILE *g_csv = NULL;
static char g_actual[512];

static void record(const char *id, const char *purpose, const char *expected, int ok)
{
    printf("%-4s %-4s %s\n      expected: %s\n      actual:   %s\n",
           id, ok ? "PASS" : "FAIL", purpose, expected, g_actual);
    if (g_csv != NULL) {
        fprintf(g_csv, "%s,\"%s\",\"%s\",\"%s\",%s\n", id, purpose, expected,
                g_actual, ok ? "PASS" : "FAIL");
    }
    if (ok) g_passed++; else g_failed++;
}

static int same_array(const int *a, const int *b, int n)
{
    return memcmp(a, b, (size_t)n * sizeof(int)) == 0;
}

/* ---------------------------------------------------------------- */

static void t01_known_valid(void)
{
    int g[] = {1, 3, 0, 2};
    ValidationResult v = validate_solution(g, 4);
    int c = count_conflicts(g, 4);
    snprintf(g_actual, sizeof(g_actual), "conflicts=%d, validator=%s", c, validation_message(v));
    record("T01", "Known valid chromosome [1,3,0,2] for N=4",
           "conflicts=0, validator=valid solution", c == 0 && v == VALID_SOLUTION);
}

static void t02_all_on_diagonal(void)
{
    int g[] = {0, 1, 2, 3};
    ValidationResult v = validate_solution(g, 4);
    int c = count_conflicts(g, 4);
    snprintf(g_actual, sizeof(g_actual), "conflicts=%d, validator=%s", c, validation_message(v));
    record("T02", "All queens on one diagonal [0,1,2,3]",
           "conflicts=6 (all pairs), validator=diagonal", c == 6 && v == INVALID_DIAGONAL);
}

static void t03_hand_calculated(void)
{
    /* Pairs (0,1),(0,2),(1,3),(2,3) conflict -> 4 */
    int g[] = {1, 0, 3, 2};
    int c = count_conflicts(g, 4);
    snprintf(g_actual, sizeof(g_actual), "conflicts=%d", c);
    record("T03", "Hand-calculated conflicts for [1,0,3,2]", "conflicts=4", c == 4);
}

static void t04_duplicate_row(void)
{
    int g[] = {1, 1, 0, 2};
    ValidationResult v = validate_solution(g, 4);
    snprintf(g_actual, sizeof(g_actual), "validator=%s", validation_message(v));
    record("T04", "Duplicate row value [1,1,0,2]", "validator=duplicate row",
           v == INVALID_DUPLICATE_ROW);
}

static void t05_out_of_range(void)
{
    int g1[] = {1, 4, 0, 2};
    int g2[] = {-1, 3, 0, 2};
    ValidationResult v1 = validate_solution(g1, 4);
    ValidationResult v2 = validate_solution(g2, 4);
    snprintf(g_actual, sizeof(g_actual), "[1,4,0,2]: %s; [-1,3,0,2]: %s",
             validation_message(v1), validation_message(v2));
    record("T05", "Out-of-range row values (4 and -1)", "both rejected as out of range",
           v1 == INVALID_OUT_OF_RANGE && v2 == INVALID_OUT_OF_RANGE);
}

static void t06_initialization(void)
{
    Rng rng;
    Individual ind;
    int trial, bad = 0;
    rng_seed(&rng, 1);
    for (trial = 0; trial < 10000; trial++) {
        int n = 1 + trial % 40;
        if (individual_init(&ind, n) != 0) { bad++; break; }
        individual_randomize(&ind, &rng);
        if (!is_permutation(ind.genes, n)) bad++;
        individual_free(&ind);
    }
    snprintf(g_actual, sizeof(g_actual), "%d invalid out of 10000", bad);
    record("T06", "Initialization always produces permutations (N=1..40)",
           "0 invalid out of 10000", bad == 0);
}

static void t07_ox_worked_example(void)
{
    int p1[] = {0, 1, 2, 3, 4, 5, 6, 7};
    int p2[] = {3, 7, 5, 1, 6, 0, 2, 4};
    int expected[] = {1, 6, 2, 3, 4, 0, 7, 5};
    int child[8];
    int i, ok;
    order_crossover_cuts(p1, p2, child, 8, 2, 4);
    ok = same_array(child, expected, 8);
    strcpy(g_actual, "child=[");
    for (i = 0; i < 8; i++) {
        char t[8];
        snprintf(t, sizeof(t), "%d%s", child[i], i < 7 ? "," : "]");
        strcat(g_actual, t);
    }
    record("T07", "OX worked example from the report (cuts 2..4)",
           "child=[1,6,2,3,4,0,7,5]", ok);
}

static void t08_crossover_permutations(void)
{
    Rng rng;
    Individual a, b;
    int c1[64], c2[64], a_copy[64], b_copy[64];
    int trial, bad = 0, parent_changed = 0;
    rng_seed(&rng, 2);
    for (trial = 0; trial < 10000; trial++) {
        int n = 2 + trial % 60;
        individual_init(&a, n);
        individual_init(&b, n);
        individual_randomize(&a, &rng);
        individual_randomize(&b, &rng);
        memcpy(a_copy, a.genes, (size_t)n * sizeof(int));
        memcpy(b_copy, b.genes, (size_t)n * sizeof(int));
        order_crossover(a.genes, b.genes, c1, c2, n, &rng);
        if (!is_permutation(c1, n) || !is_permutation(c2, n)) bad++;
        if (!same_array(a.genes, a_copy, n) || !same_array(b.genes, b_copy, n))
            parent_changed++;
        individual_free(&a);
        individual_free(&b);
    }
    snprintf(g_actual, sizeof(g_actual), "%d invalid children, %d parents modified",
             bad, parent_changed);
    record("T08", "OX crossover always produces permutations (10000 pairs)",
           "0 invalid children, 0 parents modified", bad == 0 && parent_changed == 0);
}

static void t09_mutation_permutations(void)
{
    Rng rng;
    Individual ind;
    int before[64];
    int trial, bad = 0, swap_wrong = 0;
    rng_seed(&rng, 3);
    for (trial = 0; trial < 10000; trial++) {
        int n = 2 + trial % 60, i, diff = 0;
        individual_init(&ind, n);
        individual_randomize(&ind, &rng);
        memcpy(before, ind.genes, (size_t)n * sizeof(int));
        swap_mutation(ind.genes, n, &rng);
        for (i = 0; i < n; i++) diff += ind.genes[i] != before[i];
        if (diff != 2) swap_wrong++;               /* swap changes exactly 2 */
        if (!is_permutation(ind.genes, n)) bad++;
        inversion_mutation(ind.genes, n, &rng);
        if (!is_permutation(ind.genes, n)) bad++;
        individual_free(&ind);
    }
    snprintf(g_actual, sizeof(g_actual), "%d invalid, %d swaps not changing exactly 2 genes",
             bad, swap_wrong);
    record("T09", "Swap and inversion mutation preserve permutations (10000 each)",
           "0 invalid, 0 wrong swaps", bad == 0 && swap_wrong == 0);
}

static void t10_mutation_probability(void)
{
    Rng rng;
    int g[8], before[8], trial, changed0 = 0, changed1 = 0;
    rng_seed(&rng, 4);
    for (trial = 0; trial < 1000; trial++) {
        int i;
        for (i = 0; i < 8; i++) g[i] = i;
        memcpy(before, g, sizeof(g));
        changed0 += maybe_mutate(g, 8, MUT_SWAP, 0.0, &rng);
        if (!same_array(g, before, 8)) changed0++;
        changed1 += maybe_mutate(g, 8, MUT_INVERSION, 1.0, &rng);
    }
    snprintf(g_actual, sizeof(g_actual), "prob 0: %d changes; prob 1: %d/1000 mutated",
             changed0, changed1);
    record("T10", "Mutation probability 0 never mutates, 1 always mutates",
           "prob 0: 0 changes; prob 1: 1000/1000 mutated", changed0 == 0 && changed1 == 1000);
}

static void t11_crossover_probability_zero(void)
{
    GAConfig cfg;
    Rng rng;
    Individual p1, p2, c1, c2;
    int trial, wrong = 0;
    config_default(&cfg);
    cfg.crossover_prob = 0.0;
    cfg.mutation_prob = 0.0;
    rng_seed(&rng, 5);
    individual_init(&p1, 10); individual_init(&p2, 10);
    individual_init(&c1, 10); individual_init(&c2, 10);
    for (trial = 0; trial < 1000; trial++) {
        individual_randomize(&p1, &rng);
        individual_randomize(&p2, &rng);
        ga_make_children(&cfg, &p1, &p2, &c1, &c2, &rng);
        if (!same_array(c1.genes, p1.genes, 10) || !same_array(c2.genes, p2.genes, 10))
            wrong++;
    }
    individual_free(&p1); individual_free(&p2);
    individual_free(&c1); individual_free(&c2);
    snprintf(g_actual, sizeof(g_actual), "%d children differ from their parents", wrong);
    record("T11", "Crossover probability 0 (and mutation 0) copies parents",
           "0 children differ", wrong == 0);
}

static void t12_no_shared_memory(void)
{
    GAConfig cfg;
    Rng rng;
    Individual a, b, c1, c2;
    int ok;
    individual_init(&a, 6); individual_init(&b, 6);
    individual_init(&c1, 6); individual_init(&c2, 6);
    rng_seed(&rng, 6);
    individual_randomize(&a, &rng);
    individual_copy(&b, &a);
    b.genes[0] = 99;                    /* change the copy only */
    ok = a.genes[0] != 99 && a.genes != b.genes;

    config_default(&cfg);
    cfg.crossover_prob = 0.0;
    cfg.mutation_prob = 0.0;
    individual_randomize(&b, &rng);
    ga_make_children(&cfg, &a, &b, &c1, &c2, &rng);
    c1.genes[0] = 77;                   /* change the child only */
    ok = ok && a.genes[0] != 77;

    individual_free(&a); individual_free(&b);
    individual_free(&c1); individual_free(&c2);
    snprintf(g_actual, sizeof(g_actual), ok ? "originals unchanged" : "original modified");
    record("T12", "Copies and children do not share memory with parents",
           "originals unchanged", ok);
}

static void t13_invalid_parameters(void)
{
    GAConfig base, c;
    char err[160];
    int rejected = 0, total = 0;
    config_default(&base);

#define EXPECT_REJECT(stmt) do { c = base; stmt; total++; \
        if (config_validate(&c, err, sizeof(err)) != 0) rejected++; } while (0)
    EXPECT_REJECT(c.n = 0);
    EXPECT_REJECT(c.n = -5);
    EXPECT_REJECT(c.n = MAX_BOARD_SIZE + 1);
    EXPECT_REJECT(c.population_size = 1);
    EXPECT_REJECT(c.elite_count = c.population_size);
    EXPECT_REJECT(c.elite_count = -1);
    EXPECT_REJECT(c.crossover_prob = 1.5);
    EXPECT_REJECT(c.mutation_prob = -0.1);
    EXPECT_REJECT(c.tournament_size = 0);
    EXPECT_REJECT(c.max_evaluations = c.population_size - 1);
    EXPECT_REJECT(c.max_generations = 0);
#undef EXPECT_REJECT

    snprintf(g_actual, sizeof(g_actual), "%d/%d invalid configs rejected, default %s",
             rejected, total,
             config_validate(&base, err, sizeof(err)) == 0 ? "accepted" : "rejected");
    record("T13", "Invalid parameter values are rejected",
           "11/11 invalid configs rejected, default accepted",
           rejected == total && config_validate(&base, err, sizeof(err)) == 0);
}

/* Collects generation statistics for tests T14 and T15. */
typedef struct {
    int count;
    int members[5000];
    int best[5000];
} Trace;

static void trace_cb(const GenStats *s, void *user)
{
    Trace *t = user;
    if (t->count < 5000) {
        t->members[t->count] = s->members;
        t->best[t->count] = s->best;
        t->count++;
    }
}

static void t14_odd_population(void)
{
    static Trace tr;
    GAConfig cfg;
    RunResult res;
    int i, wrong = 0, rc;
    config_default(&cfg);
    cfg.n = 32;
    cfg.population_size = 51;      /* odd */
    cfg.elite_count = 2;
    cfg.max_generations = 30;
    cfg.max_evaluations = 1000000;
    tr.count = 0;
    rc = ga_run(&cfg, &res, trace_cb, &tr);
    for (i = 0; i < tr.count - 1; i++) {   /* all but the last generation */
        if (tr.members[i] != 51) wrong++;
    }
    snprintf(g_actual, sizeof(g_actual),
             "rc=%d, %d generations logged, %d with wrong size, evals=%ld",
             rc, tr.count, wrong, res.evaluations);
    /* Without early stop: 51 + 30 * 49 = 1521 evaluations. */
    record("T14", "Odd population size (51, elite 2) keeps the size constant",
           "every generation has 51 members; evals = 51 + gens*49",
           rc == 0 && wrong == 0 &&
           (res.found || res.evaluations == 51 + (long)res.generations * 49));
    result_free(&res);
}

static void t15_elitism(void)
{
    static Trace tr;
    GAConfig cfg;
    RunResult res;
    int i, increases = 0;
    config_default(&cfg);
    cfg.n = 16;
    cfg.elite_count = 1;
    cfg.mutation_prob = 0.8;
    cfg.max_generations = 300;
    cfg.max_evaluations = 1000000;
    tr.count = 0;
    ga_run(&cfg, &res, trace_cb, &tr);
    for (i = 1; i < tr.count; i++) {
        if (tr.best[i] > tr.best[i - 1]) increases++;
    }
    snprintf(g_actual, sizeof(g_actual), "best conflicts increased %d times in %d generations",
             increases, tr.count);
    record("T15", "Elitism: the best conflict count never gets worse",
           "best conflicts increased 0 times", increases == 0 && tr.count > 1);
    result_free(&res);
}

static void t16_reproducibility(void)
{
    GAConfig cfg;
    RunResult r1, r2, s1, s2;
    int same_ga, same_rs;
    config_default(&cfg);
    cfg.n = 16;
    cfg.seed = 777;
    ga_run(&cfg, &r1, NULL, NULL);
    ga_run(&cfg, &r2, NULL, NULL);
    same_ga = r1.evaluations == r2.evaluations && r1.generations == r2.generations &&
              r1.best_conflicts == r2.best_conflicts &&
              same_array(r1.best_genes, r2.best_genes, 16);
    random_search_run(10, 50000, 777, &s1);
    random_search_run(10, 50000, 777, &s2);
    same_rs = s1.evaluations == s2.evaluations &&
              same_array(s1.best_genes, s2.best_genes, 10);
    snprintf(g_actual, sizeof(g_actual), "GA runs %s (evals %ld/%ld), random search runs %s",
             same_ga ? "identical" : "DIFFERENT", r1.evaluations, r2.evaluations,
             same_rs ? "identical" : "DIFFERENT");
    record("T16", "Same seed and configuration reproduce the same search",
           "GA runs identical, random search runs identical", same_ga && same_rs);
    result_free(&r1); result_free(&r2); result_free(&s1); result_free(&s2);
}

static void t17_termination_limits(void)
{
    GAConfig cfg;
    RunResult a, b;
    int ok;
    config_default(&cfg);
    cfg.n = 32;
    cfg.max_evaluations = 500;
    cfg.max_generations = 1000000;
    ga_run(&cfg, &a, NULL, NULL);

    cfg.max_evaluations = 10000000;
    cfg.max_generations = 3;
    ga_run(&cfg, &b, NULL, NULL);

    ok = !a.found && a.reason == TERM_EVALUATION_BUDGET && a.evaluations == 500 &&
         !b.found && b.reason == TERM_GENERATION_LIMIT && b.generations == 3;
    snprintf(g_actual, sizeof(g_actual),
             "budget run: %s, evals=%ld; generation run: %s, gens=%d",
             termination_name(a.reason), a.evaluations,
             termination_name(b.reason), b.generations);
    record("T17", "Termination at the evaluation budget and generation limit (N=32)",
           "budget run: evaluation_budget, evals=500; generation run: generation_limit, gens=3",
           ok);
    result_free(&a); result_free(&b);
}

static void t18_failure_reporting(void)
{
    RunResult r;
    int ok;
    random_search_run(32, 1000, 42, &r);
    ok = !r.found && r.reason == TERM_EVALUATION_BUDGET && r.best_conflicts > 0 &&
         is_permutation(r.best_genes, 32);
    snprintf(g_actual, sizeof(g_actual), "found=%d, reason=%s, best_conflicts=%d",
             r.found, termination_name(r.reason), r.best_conflicts);
    record("T18", "Unsuccessful run is reported as unsuccessful (random search N=32, 1000 evals)",
           "found=0, reason=evaluation_budget, best_conflicts>0", ok);
    result_free(&r);
}

static void t19_all_solutions_validated(void)
{
    GAConfig cfg;
    int s, claimed = 0, valid = 0;
    config_default(&cfg);
    cfg.n = 8;
    for (s = 0; s < 30; s++) {
        RunResult r;
        cfg.seed = (uint64_t)s;
        ga_run(&cfg, &r, NULL, NULL);
        if (r.found) {
            claimed++;
            if (validate_solution(r.best_genes, 8) == VALID_SOLUTION) valid++;
        }
        result_free(&r);
        random_search_run(6, 20000, (uint64_t)s, &r);
        if (r.found) {
            claimed++;
            if (validate_solution(r.best_genes, 6) == VALID_SOLUTION) valid++;
        }
        result_free(&r);
    }
    snprintf(g_actual, sizeof(g_actual), "%d claimed solutions, %d valid", claimed, valid);
    record("T19", "Every claimed solution passes the independent validator (60 runs)",
           "claimed == valid", claimed > 0 && claimed == valid);
}

static void t20_special_cases(void)
{
    GAConfig cfg;
    RunResult r1, r2, r3;
    int rc0, ok;
    config_default(&cfg);
    cfg.n = 1;
    ga_run(&cfg, &r1, NULL, NULL);
    cfg.n = 2;
    ga_run(&cfg, &r2, NULL, NULL);
    cfg.n = 3;
    ga_run(&cfg, &r3, NULL, NULL);
    cfg.n = 0;
    {
        RunResult r0;
        rc0 = ga_run(&cfg, &r0, NULL, NULL);
        result_free(&r0);
    }
    ok = r1.found && r2.reason == TERM_NO_SOLUTION_EXISTS &&
         r3.reason == TERM_NO_SOLUTION_EXISTS && rc0 == -1;
    snprintf(g_actual, sizeof(g_actual), "N=1 found=%d; N=2 %s; N=3 %s; N=0 rc=%d",
             r1.found, termination_name(r2.reason), termination_name(r3.reason), rc0);
    record("T20", "Special cases N=1, N=2, N=3 and N=0",
           "N=1 found=1; N=2,3 no_solution_exists; N=0 rejected (rc=-1)", ok);
    result_free(&r1); result_free(&r2); result_free(&r3);
}

static void t21_rank_selection(void)
{
    double sum = 0.0;
    int r, ok;
    Population pop;
    SelectionContext ctx;
    Rng rng;
    long counts[4] = {0, 0, 0, 0};
    int i, conflicts[4] = {5, 0, 9, 2};   /* best is index 1, worst index 2 */

    for (r = 0; r < 4; r++) sum += rank_probability(r, 4);

    population_create(&pop, 4, 4);
    for (i = 0; i < 4; i++) pop.members[i].conflicts = conflicts[i];
    pop.size = 4;
    selection_create(&ctx, 4);
    selection_prepare(&ctx, &pop);
    rng_seed(&rng, 9);
    for (i = 0; i < 100000; i++) counts[select_rank(&ctx, &rng)]++;

    /* Expected shares: best 0.4, then 0.3, 0.2, worst 0.1 */
    ok = fabs(sum - 1.0) < 1e-12 &&
         fabs(counts[1] / 100000.0 - 0.4) < 0.01 &&
         fabs(counts[3] / 100000.0 - 0.3) < 0.01 &&
         fabs(counts[0] / 100000.0 - 0.2) < 0.01 &&
         fabs(counts[2] / 100000.0 - 0.1) < 0.01;
    snprintf(g_actual, sizeof(g_actual),
             "sum=%.3f; shares best..worst = %.3f %.3f %.3f %.3f", sum,
             counts[1] / 100000.0, counts[3] / 100000.0,
             counts[0] / 100000.0, counts[2] / 100000.0);
    record("T21", "Rank selection probabilities (P=4: 0.4, 0.3, 0.2, 0.1)",
           "sum=1; shares within 0.01 of 0.4 0.3 0.2 0.1", ok);
    selection_free(&ctx);
    population_free(&pop);
}

static void t22_tournament_selection(void)
{
    Population pop;
    Rng rng;
    long counts[4] = {0, 0, 0, 0};
    int i, conflicts[4] = {5, 0, 9, 2};
    population_create(&pop, 4, 4);
    for (i = 0; i < 4; i++) pop.members[i].conflicts = conflicts[i];
    pop.size = 4;
    rng_seed(&rng, 10);
    for (i = 0; i < 100000; i++) counts[select_tournament(&pop, 2, &rng)]++;
    /* Size-2 tournament: best wins 7/16, worst only when drawn twice 1/16. */
    snprintf(g_actual, sizeof(g_actual), "best chosen %.3f, worst chosen %.3f",
             counts[1] / 100000.0, counts[2] / 100000.0);
    record("T22", "Tournament (size 2) favours better but keeps weaker individuals",
           "best about 0.4375, worst about 0.0625 (> 0)",
           fabs(counts[1] / 100000.0 - 0.4375) < 0.01 &&
           fabs(counts[2] / 100000.0 - 0.0625) < 0.01);
    population_free(&pop);
}

static void t23_statistics(void)
{
    double v[] = {2, 4, 4, 4, 5, 5, 7, 9};
    double m = stats_mean(v, 8), sd = stats_sd(v, 8), med = stats_median(v, 8);
    snprintf(g_actual, sizeof(g_actual), "mean=%.3f sd=%.3f median=%.3f", m, sd, med);
    record("T23", "Statistics helpers on {2,4,4,4,5,5,7,9}",
           "mean=5.000 sd=2.138 median=4.500",
           fabs(m - 5.0) < 1e-9 && fabs(sd - sqrt(32.0 / 7.0)) < 1e-9 &&
           fabs(med - 4.5) < 1e-9);
}

int main(void)
{
    g_csv = fopen("tests/test_results.csv", "w");
    if (g_csv == NULL) {
        printf("(Could not write tests/test_results.csv - run from the project folder.)\n");
    } else {
        fprintf(g_csv, "id,purpose,expected,actual,status\n");
    }

    printf("Running automated tests\n\n");
    t01_known_valid();
    t02_all_on_diagonal();
    t03_hand_calculated();
    t04_duplicate_row();
    t05_out_of_range();
    t06_initialization();
    t07_ox_worked_example();
    t08_crossover_permutations();
    t09_mutation_permutations();
    t10_mutation_probability();
    t11_crossover_probability_zero();
    t12_no_shared_memory();
    t13_invalid_parameters();
    t14_odd_population();
    t15_elitism();
    t16_reproducibility();
    t17_termination_limits();
    t18_failure_reporting();
    t19_all_solutions_validated();
    t20_special_cases();
    t21_rank_selection();
    t22_tournament_selection();
    t23_statistics();

    printf("\n%d passed, %d failed\n", g_passed, g_failed);
    if (g_csv != NULL) fclose(g_csv);
    return g_failed == 0 ? 0 : 1;
}