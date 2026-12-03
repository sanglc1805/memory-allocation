#ifndef ALLOCATION_ALGORITHMS_H
#define ALLOCATION_ALGORITHMS_H

#include <stddef.h>
#include "memory_manager.h"

MemoryBlock *allocate_first_fit(MemoryManager *manager, size_t requested_size);
MemoryBlock *allocate_next_fit(MemoryManager *manager, size_t requested_size);
MemoryBlock *allocate_best_fit(MemoryManager *manager, size_t requested_size);
MemoryBlock *allocate_worst_fit(MemoryManager *manager, size_t requested_size);

MemoryResult memory_manager_allocate_first_fit(MemoryManager *manager,
                                               const char *process_id,
                                               size_t requested_size);
MemoryResult memory_manager_allocate_next_fit(MemoryManager *manager,
                                              const char *process_id,
                                              size_t requested_size);
MemoryResult memory_manager_allocate_best_fit(MemoryManager *manager,
                                              const char *process_id,
                                              size_t requested_size);
MemoryResult memory_manager_allocate_worst_fit(MemoryManager *manager,
                                               const char *process_id,
                                               size_t requested_size);

#endif
