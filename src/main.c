/*
 * main.c - Program entry point and command-line options.
 *
 *   ./nqueens               interactive menu
 *   ./nqueens --experiment  run the required experiment (results/ folder)
 *   ./nqueens --help        show usage
 * Owner: both students
 */
#include <stdio.h>
#include <string.h>

#include "experiment.h"
#include "ui.h"

static void print_usage(const char *prog)
{
    printf("Usage:\n");
    printf("  %s                interactive menu\n", prog);
    printf("  %s --experiment   run the required experiment and write\n"
           "                       CSV files into the results/ folder\n", prog);
    printf("  %s --help         show this help\n", prog);
}

int main(int argc, char *argv[])
{
    if (argc == 1) {
        return ui_main_menu();
    }
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_usage(argv[0]);
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--experiment") == 0) {
        ExperimentSpec spec;
        experiment_required_spec(&spec);
        printf("Running the required experiment ('+' solved, '-' not solved)\n");
        return experiment_run(&spec) == 0 ? 0 : 1;
    }
    fprintf(stderr, "Unknown option.\n");
    print_usage(argv[0]);
    return 1;
}