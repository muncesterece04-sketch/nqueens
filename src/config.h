/*
 * config.h - Genetic algorithm configuration.
 * Owner: both students (agreed interface)
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stdio.h>

#define MIN_BOARD_SIZE 1
#define MAX_BOARD_SIZE 200

typedef enum { SEL_TOURNAMENT = 0, SEL_RANK = 1 } SelectionMethod;
typedef enum { MUT_SWAP = 0, MUT_INVERSION = 1 } MutationOperator;

typedef struct {
    int n;                       /* board size                          */
    int population_size;
    int max_generations;
    long max_evaluations;        /* fitness-evaluation budget           */
    SelectionMethod selection;
    int tournament_size;         /* used only by tournament selection   */
    double crossover_prob;       /* 0..1                                */
    MutationOperator mutation_op;
    double mutation_prob;        /* 0..1, per offspring                 */
    int elite_count;             /* 0 .. population_size-1              */
    uint64_t seed;
} GAConfig;

/* Fill cfg with sensible default values. */
void config_default(GAConfig *cfg);

/* Check every field. Returns 0 if valid; otherwise -1 and writes a
 * message into err (size errlen). */
int config_validate(const GAConfig *cfg, char *err, size_t errlen);

/* Print the configuration in a readable form. */
void config_print(FILE *out, const GAConfig *cfg);

const char *selection_name(SelectionMethod s);
const char *mutation_name(MutationOperator m);

#endif