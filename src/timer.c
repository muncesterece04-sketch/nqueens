/*
 * timer.c - Monotonic wall-clock timer (works on macOS and Linux).
 */
#define _POSIX_C_SOURCE 200809L
#include "timer.h"

#include <time.h>

double timer_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}