#include "statistics.h"

void statistics_reset(Statistics *statistics)
{
    if (statistics != NULL) {
        *statistics = (Statistics){0};
    }
}

double statistics_success_rate(const Statistics *statistics)
{
    if (statistics == NULL || statistics->allocation_requests == 0U) {
        return 0.0;
    }
    return (double)statistics->successful_allocations * 100.0 /
           (double)statistics->allocation_requests;
}

double statistics_utilization(const Statistics *statistics, size_t total_memory)
{
    if (statistics == NULL || total_memory == 0U) {
        return 0.0;
    }
    return (double)statistics->total_allocated_bytes * 100.0 /
           (double)total_memory;
}
