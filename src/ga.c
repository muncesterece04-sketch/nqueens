/*
 * ga.c - Genetic algorithm main loop.
 * Owner: Student B   Reviewer: Student A
 */
#include "ga.h"

#include <stdlib.h>
#include <string.h>

#include "crossover.h"
#include "mutation.h"
#include "population.h"
#include "selection.h"
#include "timer.h"
#include "validator.h"

void ga_make_children(const GAConfig *cfg, const Individual *p1,
                      const Individual *p2, Individual *c1, Individual *c2,
                      Rng *rng)
{
    int n = p1->n;
    if (rng_double(rng) < cfg->crossover_prob) {
        order_crossover(p1->genes, p2->genes, c1->genes, c2->genes, n, rng);
    } else {
        /* Crossover skipped: children are independent COPIES. */
        memcpy(c1->genes, p1->genes, (size_t)n * sizeof(int));
        memcpy(c2->genes, p2->genes, (size_t)n * sizeof(int));
    }
    maybe_mutate(c1->genes, n, cfg->mutation_op, cfg->mutation_prob, rng);
    maybe_mutate(c2->genes, n, cfg->mutation_op, cfg->mutation_prob, rng);
    c1->conflicts = -1;   /* must be re-evaluated */
    c2->conflicts = -1;
}

/* Everything one run needs, so that cleanup is in one place. */
typedef struct {
    Population current;
    Population next;
    SelectionContext selection;
    Individual best;      /* best individual seen so far (own copy) */
    Individual spare;     /* scratch child for odd population sizes */
    long evaluations;
    int found;
} GAState;

static void state_free(GAState *s)
{
    population_free(&s->current);
    population_free(&s->next);
    selection_free(&s->selection);
    individual_free(&s->best);
    individual_free(&s->spare);
}

static int state_create(GAState *s, const GAConfig *cfg)
{
    memset(s, 0, sizeof(*s));
    if (population_create(&s->current, cfg->population_size, cfg->n) != 0 ||
        population_create(&s->next, cfg->population_size, cfg->n) != 0 ||
        selection_create(&s->selection, cfg->population_size) != 0 ||
        individual_init(&s->best, cfg->n) != 0 ||
        individual_init(&s->spare, cfg->n) != 0) {
        state_free(s);
        return -1;
    }
    s->best.conflicts = -1;
    return 0;
}

/* Evaluate one new individual, update the best copy and the counters. */
static void evaluate_new(GAState *s, Individual *ind)
{
    individual_evaluate(ind);
    s->evaluations++;
    if (s->best.conflicts < 0 || ind->conflicts < s->best.conflicts) {
        individual_copy(&s->best, ind);
    }
    if (ind->conflicts == 0) {
        s->found = 1;
    }
}

static void report(const Population *pop, int generation, long evaluations,
                   GenerationCallback cb, void *user)
{
    GenStats st;
    if (cb == NULL || pop->size == 0) {
        return;
    }
    st.generation = generation;
    st.evaluations = evaluations;
    st.members = pop->size;
    population_stats(pop, &st.best, &st.average, &st.worst);
    cb(&st, user);
}

int ga_run(const GAConfig *cfg, RunResult *out,
           GenerationCallback callback, void *user_data)
{
    char err[128];
    GAState s;
    Rng rng;
    int generation = 0;
    double start;
    TerminationReason reason = TERM_ERROR;

    result_init(out);
    out->config = *cfg;
    out->n = cfg->n;

    if (config_validate(cfg, err, sizeof(err)) != 0) {
        return -1;
    }
    if (cfg->n == 2 || cfg->n == 3) {
        out->reason = TERM_NO_SOLUTION_EXISTS;
        return 0;
    }
    if (state_create(&s, cfg) != 0) {
        return -1;
    }

    rng_seed(&rng, cfg->seed);
    start = timer_now();

    /* ---- Generation 0: random permutations ---- */
    while (s.current.size < cfg->population_size && !s.found) {
        Individual *ind = &s.current.members[s.current.size];
        individual_randomize(ind, &rng);
        evaluate_new(&s, ind);
        s.current.size++;
    }
    report(&s.current, 0, s.evaluations, callback, user_data);

    /* ---- Main loop ---- */
    while (!s.found) {
        Population tmp;
        int e;

        if (generation >= cfg->max_generations) {
            reason = TERM_GENERATION_LIMIT;
            break;
        }
        if (s.evaluations >= cfg->max_evaluations) {
            reason = TERM_EVALUATION_BUDGET;
            break;
        }
        generation++;

        selection_prepare(&s.selection, &s.current);
        s.next.size = 0;

        /* Elitism: copy the best individuals unchanged. */
        for (e = 0; e < cfg->elite_count; e++) {
            individual_copy(&s.next.members[e],
                            &s.current.members[s.selection.order[e]]);
            s.next.size++;
        }

        /* Fill the rest with children. Parents stay in 'current' and are
         * never overwritten while this generation is being built. */
        while (s.next.size < cfg->population_size && !s.found &&
               s.evaluations < cfg->max_evaluations) {
            int i1 = select_parent(cfg, &s.current, &s.selection, &rng);
            int i2 = select_parent(cfg, &s.current, &s.selection, &rng);
            Individual *c1 = &s.next.members[s.next.size];
            int room_for_two = s.next.size + 1 < cfg->population_size;
            /* With an odd number of free places the second child goes to
             * a scratch individual and is discarded (not evaluated). */
            Individual *c2 = room_for_two ? &s.next.members[s.next.size + 1]
                                          : &s.spare;

            ga_make_children(cfg, &s.current.members[i1],
                             &s.current.members[i2], c1, c2, &rng);

            evaluate_new(&s, c1);
            s.next.size++;
            if (s.found || s.evaluations >= cfg->max_evaluations ||
                !room_for_two) {
                continue;
            }
            evaluate_new(&s, c2);
            s.next.size++;
        }

        report(&s.next, generation, s.evaluations, callback, user_data);

        /* The new generation becomes the current one (swap, no copying). */
        tmp = s.current;
        s.current = s.next;
        s.next = tmp;
    }

    out->elapsed_sec = timer_now() - start;
    out->evaluations = s.evaluations;
    out->generations = generation;
    out->best_conflicts = s.best.conflicts;
    out->best_genes = malloc((size_t)cfg->n * sizeof(int));
    if (out->best_genes != NULL) {
        memcpy(out->best_genes, s.best.genes, (size_t)cfg->n * sizeof(int));
    }

    if (s.found) {
        /* Never trust the stored fitness: validate independently. */
        if (out->best_genes != NULL &&
            validate_solution(out->best_genes, cfg->n) == VALID_SOLUTION) {
            out->found = 1;
            reason = TERM_SOLUTION_FOUND;
        } else {
            reason = TERM_ERROR;
        }
    }
    out->reason = reason;

    state_free(&s);
    return out->best_genes == NULL ? -1 : 0;
}