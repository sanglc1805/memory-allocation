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
    if (operation->type != OP_ALLOCATE) {
        return MEMORY_INVALID_ARGUMENT;
    }
    return memory_manager_allocate_algorithm(manager, algorithm,
                                             operation->process_id,
                                             operation->size);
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

    printf("\nSo sánh trên các bản sao độc lập\n");
    for (index = 0U; index < sizeof(algorithms) / sizeof(algorithms[0]); index++) {
        MemoryManager clone = {0};
        size_t operation_index;
        if (memory_manager_clone(initial, &clone) != MEMORY_OK) {
            printf("%s: không thể tạo bản sao.\n", algorithm_name(algorithms[index]));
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
        /* Show where each process actually landed, not just aggregate numbers. */
        display_processes(&clone);
        memory_manager_destroy(&clone);
    }
}
