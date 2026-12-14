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
    MemoryResult result = memory_manager_allocate_with(manager, allocate_next_fit,
                                                       process_id, requested_size);
    if (result == MEMORY_OK) {
        /*
         * Only Next Fit owns the cursor. Other algorithms must not move it, so
         * the address is updated here and not in the shared allocation path.
         */
        MemoryBlock *block = memory_manager_find_process_block(manager,
                                                               process_id);
        if (block != NULL) {
            manager->next_search_address = block->start_address + block->size;
            manager->next_search_initialized = true;
        }
    }
    return result;
}
