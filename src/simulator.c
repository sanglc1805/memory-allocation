#include "simulator.h"

#include "display.h"

#include <stdio.h>

MemoryResult simulator_apply_operation(MemoryManager *manager,
                                       AlgorithmType algorithm,
                                       const Operation *operation)
{
    if (manager == NULL || operation == NULL) return MEMORY_INVALID_ARGUMENT;
    if (operation->type == OP_FREE) {
        return memory_manager_deallocate(manager, operation->process_id);
    }
    switch (algorithm) {
    case ALGORITHM_FIRST_FIT:
        return memory_manager_allocate_first_fit(manager, operation->process_id,
                                                 operation->size);
    case ALGORITHM_NEXT_FIT:
        return memory_manager_allocate_next_fit(manager, operation->process_id,
                                                operation->size);
    case ALGORITHM_BEST_FIT:
        return memory_manager_allocate_best_fit(manager, operation->process_id,
                                                operation->size);
    case ALGORITHM_WORST_FIT:
        return memory_manager_allocate_worst_fit(manager, operation->process_id,
                                                 operation->size);
    default:
        return MEMORY_INVALID_ARGUMENT;
    }
}

static const char *algorithm_name(AlgorithmType algorithm)
{
    switch (algorithm) {
    case ALGORITHM_FIRST_FIT: return "First Fit";
    case ALGORITHM_NEXT_FIT: return "Next Fit";
    case ALGORITHM_BEST_FIT: return "Best Fit";
    case ALGORITHM_WORST_FIT: return "Worst Fit";
    default: return "Unknown";
    }
}

void simulator_compare(const MemoryManager *initial,
                       const Operation *operations, size_t operation_count)
{
    const AlgorithmType algorithms[] = {
        ALGORITHM_FIRST_FIT, ALGORITHM_NEXT_FIT,
        ALGORITHM_BEST_FIT, ALGORITHM_WORST_FIT
    };
    size_t index;
    if (initial == NULL || operations == NULL) return;

    printf("\nComparison on independent clones\n");
    for (index = 0U; index < sizeof(algorithms) / sizeof(algorithms[0]); index++) {
        MemoryManager clone = {0};
        size_t operation_index;
        if (memory_manager_clone(initial, &clone) != MEMORY_OK) {
            printf("%s: unable to create clone.\n", algorithm_name(algorithms[index]));
            continue;
        }
        /* Statistics describe this comparison workload, not previous UI actions. */
        statistics_reset(&clone.statistics);
        clone.statistics.total_allocated_bytes = memory_manager_used_bytes(&clone);
        /* Every algorithm receives exactly the same operation sequence. */
        for (operation_index = 0U; operation_index < operation_count;
             operation_index++) {
            (void)simulator_apply_operation(&clone, algorithms[index],
                                            &operations[operation_index]);
        }
        printf("\n[%s]\n", algorithm_name(algorithms[index]));
        display_statistics(&clone);
        memory_manager_destroy(&clone);
    }
}
