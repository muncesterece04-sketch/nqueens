/*
 * validator.c - Independent final-solution validator.
 * Owner: Student A   Reviewer: Student B
 */
#include "validator.h"

#include <stdlib.h>

ValidationResult validate_solution(const int *genes, int n)
{
    int i, j;
    char *row_used;

    if (genes == NULL || n <= 0) {
        return INVALID_NULL;
    }

    /* 1) Every row value in range. (One queen per column is guaranteed
     *    by the representation: the array has exactly n entries.) */
    for (i = 0; i < n; i++) {
        if (genes[i] < 0 || genes[i] >= n) {
            return INVALID_OUT_OF_RANGE;
        }
    }

    /* 2) No row used twice. */
    row_used = calloc((size_t)n, 1);
    if (row_used == NULL) {
        return INVALID_NULL;
    }
    for (i = 0; i < n; i++) {
        if (row_used[genes[i]]) {
            free(row_used);
            return INVALID_DUPLICATE_ROW;
        }
        row_used[genes[i]] = 1;
    }
    free(row_used);

    /* 3) No diagonal conflicts. */
    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            if (abs(genes[i] - genes[j]) == j - i) {
                return INVALID_DIAGONAL;
            }
        }
    }
    return VALID_SOLUTION;
}

const char *validation_message(ValidationResult r)
{
    switch (r) {
    case VALID_SOLUTION:        return "valid solution";
    case INVALID_NULL:          return "missing chromosome or invalid size";
    case INVALID_OUT_OF_RANGE:  return "a row value is out of range";
    case INVALID_DUPLICATE_ROW: return "two queens share a row";
    case INVALID_DIAGONAL:      return "two queens share a diagonal";
    }
    return "unknown";
}