#include "allocation_algorithms.h"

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
