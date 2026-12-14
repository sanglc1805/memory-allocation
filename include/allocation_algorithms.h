#ifndef ALLOCATION_ALGORITHMS_H
#define ALLOCATION_ALGORITHMS_H

#include <stddef.h>
#include "memory_manager.h"

typedef enum {
    ALGORITHM_FIRST_FIT = 1,
    ALGORITHM_NEXT_FIT,
    ALGORITHM_BEST_FIT,
    ALGORITHM_WORST_FIT
} AlgorithmType;

/*
 * A selector looks at the memory and returns the FREE block that one
 * algorithm wants to use, or NULL when no block is big enough. It only
 * chooses; it never changes the memory.
 */
typedef MemoryBlock *(*BlockSelector)(MemoryManager *manager,
                                      size_t requested_size);

/*
 * Common allocation path shared by all algorithms:
 * count the request, validate it, ask the selector for a block, then
 * allocate from that block. Statistics are counted exactly once.
 */
MemoryResult memory_manager_allocate_with(MemoryManager *manager,
                                          BlockSelector selector,
                                          const char *process_id,
                                          size_t requested_size);

/* Chay mot thuat toan theo ma AlgorithmType, dung chung cho menu, batch va test. */
MemoryResult memory_manager_allocate_algorithm(MemoryManager *manager,
                                               AlgorithmType algorithm,
                                               const char *process_id,
                                               size_t requested_size);

/* Ten ngan cua thuat toan, dung khi in bang so sanh. */
const char *algorithm_name(AlgorithmType algorithm);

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
