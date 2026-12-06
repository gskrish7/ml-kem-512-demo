#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>

uint64_t monotonic_time_ns(void);
void print_elapsed_us(const char *label, uint64_t start_ns, uint64_t end_ns);

#endif
