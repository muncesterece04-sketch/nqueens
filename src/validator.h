/*
 * validator.h - Independent final-solution validator.
 *
 * It never trusts a stored fitness value; it checks the chromosome directly.
 * Owner: Student A   Reviewer: Student B
 */
#ifndef VALIDATOR_H
#define VALIDATOR_H

typedef enum {
    VALID_SOLUTION = 0,
    INVALID_NULL,          /* no chromosome / bad size          */
    INVALID_OUT_OF_RANGE,  /* a row value is <0 or >=n          */
    INVALID_DUPLICATE_ROW, /* two queens in the same row        */
    INVALID_DIAGONAL       /* two queens on the same diagonal   */
} ValidationResult;

/* Check that genes describe a complete, conflict-free N-Queens solution. */
ValidationResult validate_solution(const int *genes, int n);

/* Human-readable description of a validation result. */
const char *validation_message(ValidationResult r);

#endif