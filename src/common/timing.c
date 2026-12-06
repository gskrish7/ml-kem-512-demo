#define _POSIX_C_SOURCE 200809L
#include "timing.h"

#include <stdio.h>
#include <time.h>

uint64_t monotonic_time_ns(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

void print_elapsed_us(const char *label, uint64_t start_ns, uint64_t end_ns)
{
    uint64_t elapsed = end_ns >= start_ns ? end_ns - start_ns : 0;
    printf("%s: %.3f us\n", label, (double)elapsed / 1000.0);
}
