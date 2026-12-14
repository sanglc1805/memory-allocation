#include "allocation_algorithms.h"

const char *algorithm_name(AlgorithmType algorithm)
{
    switch (algorithm) {
    case ALGORITHM_FIRST_FIT: return "First Fit";
    case ALGORITHM_NEXT_FIT: return "Next Fit";
    case ALGORITHM_BEST_FIT: return "Best Fit";
    case ALGORITHM_WORST_FIT: return "Worst Fit";
    default: return "Không xác định";
    }
}

MemoryResult memory_manager_allocate_algorithm(MemoryManager *manager,
                                               AlgorithmType algorithm,
                                               const char *process_id,
                                               size_t requested_size)
{
    switch (algorithm) {
    case ALGORITHM_FIRST_FIT:
        return memory_manager_allocate_first_fit(manager, process_id,
                                                 requested_size);
    case ALGORITHM_NEXT_FIT:
        return memory_manager_allocate_next_fit(manager, process_id,
                                                requested_size);
    case ALGORITHM_BEST_FIT:
        return memory_manager_allocate_best_fit(manager, process_id,
                                                requested_size);
    case ALGORITHM_WORST_FIT:
        return memory_manager_allocate_worst_fit(manager, process_id,
                                                 requested_size);
    default:
        return MEMORY_INVALID_ARGUMENT;
    }
}

MemoryResult memory_manager_allocate_with(MemoryManager *manager,
                                          BlockSelector selector,
                                          const char *process_id,
                                          size_t requested_size)
{
    MemoryBlock *block;
    MemoryResult validation;

    if (manager == NULL || selector == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }
    manager->statistics.allocation_requests++;
    validation = memory_manager_validate_allocation_request(manager, process_id,
                                                            requested_size);
    if (validation != MEMORY_OK) {
        manager->statistics.failed_allocations++;
        return validation;
    }
    block = selector(manager, requested_size);
    if (block == NULL) {
        manager->statistics.failed_allocations++;
        return MEMORY_NO_SUITABLE_BLOCK;
    }
    return memory_manager_allocate_from_block(manager, block, process_id,
                                              requested_size);
}
