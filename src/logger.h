/*
 * logger.h - Per-generation progress log in CSV format.
 *
 * Columns: generation,best_conflicts,average_conflicts,worst_conflicts,
 *          cumulative_evaluations,members
 * Owner: Student B   Reviewer: Student A
 */
#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>
#include "ga.h"

/* Open a CSV log file and write the header. Returns NULL on failure. */
FILE *log_open(const char *path);

/* GenerationCallback that writes one row; user_data must be a FILE*. */
void log_generation(const GenStats *stats, void *user_data);

/* GenerationCallback that prints one line to the console every
 * 'interval' generations; user_data must point to an int interval. */
void log_console(const GenStats *stats, void *user_data);

#endif