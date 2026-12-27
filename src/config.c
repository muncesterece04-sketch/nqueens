/*
 * config.c - Genetic algorithm configuration.
 * Owner: both students (agreed interface)
 */
#include "config.h"

void config_default(GAConfig *cfg)
{
    cfg->n = 8;
    cfg->population_size = 100;
    cfg->max_generations = 1000;
    cfg->max_evaluations = 100000;
    cfg->selection = SEL_TOURNAMENT;
    cfg->tournament_size = 3;
    cfg->crossover_prob = 0.9;
    cfg->mutation_op = MUT_SWAP;
    cfg->mutation_prob = 0.2;
    cfg->elite_count = 2;
    cfg->seed = 12345;
}

int config_validate(const GAConfig *cfg, char *err, size_t errlen)
{
    if (cfg->n < MIN_BOARD_SIZE || cfg->n > MAX_BOARD_SIZE) {
        snprintf(err, errlen, "board size must be between %d and %d",
                 MIN_BOARD_SIZE, MAX_BOARD_SIZE);
        return -1;
    }
    if (cfg->population_size < 2 || cfg->population_size > 100000) {
        snprintf(err, errlen, "population size must be between 2 and 100000");
        return -1;
    }
    if (cfg->max_generations < 1) {
        snprintf(err, errlen, "maximum generations must be at least 1");
        return -1;
    }
    if (cfg->max_evaluations < cfg->population_size) {
        snprintf(err, errlen,
                 "evaluation budget must be at least the population size (%d)",
                 cfg->population_size);
        return -1;
    }
    if (cfg->selection != SEL_TOURNAMENT && cfg->selection != SEL_RANK) {
        snprintf(err, errlen, "unknown selection method");
        return -1;
    }
    if (cfg->selection == SEL_TOURNAMENT &&
        (cfg->tournament_size < 1 || cfg->tournament_size > cfg->population_size)) {
        snprintf(err, errlen, "tournament size must be between 1 and the population size");
        return -1;
    }
    if (!(cfg->crossover_prob >= 0.0 && cfg->crossover_prob <= 1.0)) {
        snprintf(err, errlen, "crossover probability must be between 0 and 1");
        return -1;
    }
    if (cfg->mutation_op != MUT_SWAP && cfg->mutation_op != MUT_INVERSION) {
        snprintf(err, errlen, "unknown mutation operator");
        return -1;
    }
    if (!(cfg->mutation_prob >= 0.0 && cfg->mutation_prob <= 1.0)) {
        snprintf(err, errlen, "mutation probability must be between 0 and 1");
        return -1;
    }
    if (cfg->elite_count < 0 || cfg->elite_count >= cfg->population_size) {
        snprintf(err, errlen, "elite count must be >= 0 and smaller than the population size");
        return -1;
    }
    return 0;
}

const char *selection_name(SelectionMethod s)
{
    return s == SEL_RANK ? "rank" : "tournament";
}

const char *mutation_name(MutationOperator m)
{
    return m == MUT_INVERSION ? "inversion" : "swap";
}

void config_print(FILE *out, const GAConfig *cfg)
{
    fprintf(out, "  Board size (N)        : %d\n", cfg->n);
    fprintf(out, "  Population size       : %d\n", cfg->population_size);
    fprintf(out, "  Max generations       : %d\n", cfg->max_generations);
    fprintf(out, "  Max fitness evals     : %ld\n", cfg->max_evaluations);
    fprintf(out, "  Selection             : %s", selection_name(cfg->selection));
    if (cfg->selection == SEL_TOURNAMENT) {
        fprintf(out, " (size %d)", cfg->tournament_size);
    }
    fprintf(out, "\n");
    fprintf(out, "  Crossover (OX) prob.  : %.3f\n", cfg->crossover_prob);
    fprintf(out, "  Mutation              : %s, prob. %.3f per offspring\n",
            mutation_name(cfg->mutation_op), cfg->mutation_prob);
    fprintf(out, "  Elite individuals     : %d\n", cfg->elite_count);
    fprintf(out, "  Random seed           : %llu\n", (unsigned long long)cfg->seed);
}