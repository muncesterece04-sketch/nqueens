Note: this file was written down after the first experiment run.

# Experiment plan
Question: how do selection method and mutation rate affect success and search effort?

- H1: the GA outperforms random search for N = 16 and 32.
- H2: tournament selection needs fewer evaluations than rank-based selection.
- H3: very low or very high mutation performs worse than the baseline.

Setup: N = 4, 8, 16, 32; seeds 1000-1009; population 100; crossover 0.9; elitism 2.
Measurements: success rate, evaluations, time, conflicts of failed runs.
