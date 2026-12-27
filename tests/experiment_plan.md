# Experiment plan

Research question: How do selection method and mutation rate influence the
success and search effort of a genetic algorithm for N-Queens?

Hypotheses:
- H1: The GA will outperform random search for N = 16 and 32.
- H2: Tournament selection (A) will need fewer evaluations than rank-based selection (B).
- H3: Very low (C) or very high (D) mutation will perform worse than the baseline (A).

Independent variables: selection method, mutation probability (0.05, 0.20, 0.80),
board size (4, 8, 16, 32), search method (GA, random search).

Controlled: population 100, crossover 0.9, elitism 2, swap mutation,
seeds 1000-1009, same evaluation budget for all methods at each N.

Measurements: success rate, evaluations to first solution (successful runs only),
execution time, best conflicts of unsuccessful runs, standard deviation.