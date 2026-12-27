# Makefile for the N-Queens genetic algorithm project.
#
#   make              build the program  (./nqueens)
#   make test         build and run the automated tests
#   make experiment   run the required experiment (writes into results/)
#   make debug        build with AddressSanitizer to find memory errors
#   make clean        delete build files

CC      = cc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -O2
LDLIBS  = -lm

LIB_SRC = src/rng.c src/individual.c src/validator.c src/config.c \
	      src/population.c src/selection.c src/crossover.c src/mutation.c \
	      src/result.c src/timer.c src/ga.c src/random_search.c \
	      src/logger.c src/experiment.c src/ui.c
HEADERS = $(wildcard src/*.h)

all: nqueens

nqueens: $(LIB_SRC) src/main.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(LIB_SRC) src/main.c $(LDLIBS)

test_runner: $(LIB_SRC) tests/test_main.c $(HEADERS)
	$(CC) $(CFLAGS) -Isrc -o $@ $(LIB_SRC) tests/test_main.c $(LDLIBS)

test: test_runner
	./test_runner

experiment: nqueens
	mkdir -p results
	./nqueens --experiment

debug: CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g -O0 -fsanitize=address,undefined
debug: clean
	$(CC) $(CFLAGS) -o nqueens $(LIB_SRC) src/main.c $(LDLIBS)
	$(CC) $(CFLAGS) -Isrc -o test_runner $(LIB_SRC) tests/test_main.c $(LDLIBS)

clean:
	rm -f nqueens test_runner

.PHONY: all test experiment debug clean