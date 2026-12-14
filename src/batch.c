#include "batch.h"

#include <stdint.h>
#include <stdlib.h>

/* Thu tu nay duoc giu co dinh: results[i] tuong ung voi phan tu i. */
static const AlgorithmType BATCH_ALGORITHMS[BATCH_ALGORITHM_COUNT] = {
    ALGORITHM_FIRST_FIT,
    ALGORITHM_NEXT_FIT,
    ALGORITHM_BEST_FIT,
    ALGORITHM_WORST_FIT
};

void batch_result_free(BatchResult *result)
{
    if (result == NULL) {
        return;
    }
    free(result->outcomes);
    result->outcomes = NULL;
    result->process_count = 0U;
}

/* Chay mot thuat toan tren danh sach tien trinh va ghi ket qua. */
static void run_one_algorithm(AlgorithmType algorithm,
                              const size_t *block_sizes, size_t block_count,
                              size_t total_memory,
                              const ProcessRequest *processes,
                              size_t process_count, BatchResult *out)
{
    MemoryManager manager = {0};
    size_t index;

    out->algorithm = algorithm;
    out->process_count = process_count;
    out->error = block_sizes == NULL
                     ? memory_manager_init(&manager, total_memory)
                     : memory_manager_init_from_blocks(&manager, block_sizes,
                                                       block_count);
    if (out->error != MEMORY_OK) {
        return;
    }
    if (process_count > 0U) {
        out->outcomes = calloc(process_count, sizeof(*out->outcomes));
        if (out->outcomes == NULL) {
            out->error = MEMORY_ALLOCATION_FAILED;
            memory_manager_destroy(&manager);
            return;
        }
    }

    for (index = 0U; index < process_count; index++) {
        BatchOutcome *outcome = &out->outcomes[index];
        size_t inspected_before = manager.statistics.inspected_blocks;
        MemoryBlock *block;

        outcome->status = memory_manager_allocate_algorithm(&manager, algorithm,
                                                            processes[index].process_id,
                                                            processes[index].size);
        outcome->inspected_blocks =
            manager.statistics.inspected_blocks - inspected_before;
        if (outcome->status == MEMORY_OK) {
            block = memory_manager_find_process_block(&manager,
                                                      processes[index].process_id);
            if (block != NULL) {
                outcome->start_address = block->start_address;
                outcome->allocated_size = block->size;
            }
            out->succeeded++;
        } else {
            out->failed++;
        }
    }

    out->inspected_blocks = manager.statistics.inspected_blocks;
    out->free_bytes = memory_manager_free_bytes(&manager);
    out->largest_free_block = memory_manager_largest_free_block(&manager);
    out->internal_fragmentation_bytes =
        manager.statistics.internal_fragmentation_bytes;
    memory_manager_destroy(&manager);
}

static MemoryResult run_all_algorithms(const size_t *block_sizes,
                                       size_t block_count, size_t total_memory,
                                       const ProcessRequest *processes,
                                       size_t process_count,
                                       BatchResult results[BATCH_ALGORITHM_COUNT])
{
    MemoryResult overall = MEMORY_OK;
    size_t algorithm_index;
    size_t index;

    if (results == NULL || (processes == NULL && process_count > 0U)) {
        return MEMORY_INVALID_ARGUMENT;
    }
    if (total_memory == 0U) {
        return MEMORY_INVALID_SIZE;
    }
    for (index = 0U; index < BATCH_ALGORITHM_COUNT; index++) {
        results[index] = (BatchResult){0};
    }

    for (algorithm_index = 0U; algorithm_index < BATCH_ALGORITHM_COUNT;
         algorithm_index++) {
        run_one_algorithm(BATCH_ALGORITHMS[algorithm_index], block_sizes,
                          block_count, total_memory, processes, process_count,
                          &results[algorithm_index]);
        if (results[algorithm_index].error != MEMORY_OK) {
            overall = results[algorithm_index].error;
        }
    }
    return overall;
}

MemoryResult batch_run_all(size_t total_memory,
                           const ProcessRequest *processes,
                           size_t process_count,
                           BatchResult results[BATCH_ALGORITHM_COUNT])
{
    return run_all_algorithms(NULL, 0U, total_memory, processes,
                              process_count, results);
}

MemoryResult batch_run_all_from_blocks(const size_t *block_sizes,
                                       size_t block_count,
                                       const ProcessRequest *processes,
                                       size_t process_count,
                                       BatchResult results[BATCH_ALGORITHM_COUNT])
{
    size_t total = 0U;
    size_t index;

    if (block_sizes == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }
    /* Cong truoc de kiem tra tran; manager cung kiem tra lai khi khoi tao. */
    for (index = 0U; index < block_count; index++) {
        if (block_sizes[index] == 0U || total > SIZE_MAX - block_sizes[index]) {
            return MEMORY_INVALID_SIZE;
        }
        total += block_sizes[index];
    }
    return run_all_algorithms(block_sizes, block_count, total, processes,
                              process_count, results);
}
