#ifndef STATISTICS_H
#define STATISTICS_H

#include <stddef.h>

typedef struct {
    size_t allocation_requests;
    size_t successful_allocations;
    size_t failed_allocations;
    size_t deallocation_requests;
    size_t successful_deallocations;
    size_t split_operations;
    size_t coalescing_operations;
    size_t inspected_blocks;
    size_t total_allocated_bytes;
    /* Bytes wasted inside allocated blocks (block size - requested size).
       Always 0 in variable-partition mode; used by fixed-partition mode. */
    size_t internal_fragmentation_bytes;
} Statistics;

void statistics_reset(Statistics *statistics);
double statistics_success_rate(const Statistics *statistics);
double statistics_utilization(const Statistics *statistics, size_t total_memory);

#endif
