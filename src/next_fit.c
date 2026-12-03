#include "allocation_algorithms.h"

static MemoryBlock *find_start_block(const MemoryManager *manager,
                                     size_t address)
{
    MemoryBlock *current;
    for (current = manager->head; current != NULL; current = current->next) {
        if (address < current->start_address + current->size)
            return current;
    }
    return manager->head;
}

MemoryBlock *allocate_next_fit(MemoryManager *manager, size_t requested_size)
{
    MemoryBlock *start;
    MemoryBlock *current;
    bool wrapped = false;

    if (manager == NULL || requested_size == 0U || manager->head == NULL)
        return NULL;
    start = find_start_block(manager,
                             manager->next_search_initialized ?
                             manager->next_search_address : 0U);
    current = start;
    while (current != NULL) {
        manager->statistics.inspected_blocks++;
        if (current->status == BLOCK_FREE && current->size >= requested_size)
            return current;

        current = current->next;
        if (current == NULL && !wrapped) {
            current = manager->head;
            wrapped = true;
        }
        if (wrapped && current == start)
            break;
    }
    return NULL;
}

MemoryResult memory_manager_allocate_next_fit(MemoryManager *manager,
                                              const char *process_id,
                                              size_t requested_size)
{
    MemoryBlock *block;
    MemoryResult validation;
    if (manager == NULL) return MEMORY_INVALID_ARGUMENT;
    manager->statistics.allocation_requests++;
    validation = memory_manager_validate_allocation_request(manager, process_id,
                                                            requested_size);
    if (validation != MEMORY_OK) {
        manager->statistics.failed_allocations++;
        return validation;
    }
    block = allocate_next_fit(manager, requested_size);
    if (block == NULL) {
        manager->statistics.failed_allocations++;
        return MEMORY_NO_SUITABLE_BLOCK;
    }
    return memory_manager_allocate_from_block(manager, block, process_id,
                                              requested_size);
}
