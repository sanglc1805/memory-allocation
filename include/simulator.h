#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <stddef.h>
#include "allocation_algorithms.h"

typedef enum {
    OP_ALLOCATE = 1,
    OP_FREE = 2
} OperationType;

typedef struct {
    OperationType type;
    char process_id[PROCESS_ID_MAX + 1U];
    size_t size;
} Operation;

typedef enum {
    ALGORITHM_FIRST_FIT = 1,
    ALGORITHM_NEXT_FIT,
    ALGORITHM_BEST_FIT,
    ALGORITHM_WORST_FIT
} AlgorithmType;

MemoryResult simulator_apply_operation(MemoryManager *manager,
                                       AlgorithmType algorithm,
                                       const Operation *operation);
void simulator_compare(const MemoryManager *initial,
                       const Operation *operations, size_t operation_count);

#endif
