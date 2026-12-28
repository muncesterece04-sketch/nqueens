# N-Queens Genetic Algorithm Solver

CS3005 Term Project 3, written in C.

## Dependencies
A C compiler and make (macOS: xcode-select --install).

## Build and run
    make              # build
    ./nqueens         # interactive menu
    make test         # run the 23 tests
    make experiment   # run the required experiment
    make clean        # remove built programs

## Menu example
Press 5, enter 4, then 1 3 0 2 to validate a chromosome. Press 0 to exit.
## Experiment output
`make experiment` runs configurations A-D and random search for
N = 4, 8, 16 and 32 with 10 seeds each (seed = 1000 + repetition).
The results are written to the `results/` folder:
- `experiment_summary.csv`: success rate, evaluations and time per method and N
- `experiment_runs.csv`: one row for every run
- `experiment_convergence.csv`: mean best conflicts per generation
- `experiment_settings.txt`: all settings and budgets
- `experiment_logs/`: generation log of every GA run
