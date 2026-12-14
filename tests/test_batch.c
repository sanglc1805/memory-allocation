/*
 * Test API batch_run_all: chay 4 thuat toan tren cung danh sach tien trinh.
 * Khong phu thuoc giao dien.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "batch.h"

static size_t count_block_visits(const BatchResult *result)
{
    size_t total = 0U;
    size_t i;
    for (i = 0U; i < result->process_count; i++) {
        total += result->outcomes[i].inspected_blocks;
    }
    return total;
}

/* Bo nho trong 1000 KB: ca 4 thuat toan giong nhau vi chi co 1 khoi trong. */
static void test_dynamic_run(void)
{
    static const size_t SIZES[4] = {212U, 417U, 112U, 426U};
    static const size_t EXPECTED[3] = {0U, 212U, 629U};
    ProcessRequest processes[4];
    BatchResult results[BATCH_ALGORITHM_COUNT];
    size_t i;
    size_t algorithm;

    for (i = 0U; i < 4U; i++) {
        (void)snprintf(processes[i].process_id, sizeof(processes[i].process_id),
                       "P%zu", i + 1U);
        processes[i].size = SIZES[i];
    }
    assert(batch_run_all(1000U, processes, 4U, results) == MEMORY_OK);

    for (algorithm = 0U; algorithm < BATCH_ALGORITHM_COUNT; algorithm++) {
        const BatchResult *run = &results[algorithm];
        assert(run->error == MEMORY_OK);
        assert(run->process_count == 4U);
        assert(run->outcomes != NULL);
        assert(run->succeeded == 3U);
        assert(run->failed == 1U);
        for (i = 0U; i < 3U; i++) {
            assert(run->outcomes[i].status == MEMORY_OK);
            assert(run->outcomes[i].start_address == EXPECTED[i]);
            assert(run->outcomes[i].allocated_size == SIZES[i]);
            assert(run->outcomes[i].inspected_blocks >= 1U);
        }
        /* 1000 - (212 + 417 + 112) = 259 KB con lai, P4 can 426 KB. */
        assert(run->outcomes[3].status == MEMORY_NO_SUITABLE_BLOCK);
        assert(run->free_bytes == 259U);
        assert(run->largest_free_block == 259U);
        assert(run->internal_fragmentation_bytes == 0U);
        assert(run->inspected_blocks == count_block_visits(run));
    }
    for (i = 0U; i < BATCH_ALGORITHM_COUNT; i++) {
        batch_result_free(&results[i]);
    }
}

/* Che do khoi co dinh: 4 thuat toan cho ket qua khac nhau. */
static void test_fixed_blocks_run(void)
{
    static const size_t BLOCKS[5] = {100U, 500U, 200U, 300U, 600U};
    static const size_t SIZES[4] = {212U, 417U, 112U, 426U};
    static const size_t FIRST[4] = {100U, 1100U, 600U, (size_t)-1};
    static const size_t NEXT[4] = {100U, 1100U, 600U, (size_t)-1};
    static const size_t BEST[4] = {800U, 100U, 600U, 1100U};
    static const size_t WORST[4] = {1100U, 100U, 800U, (size_t)-1};
    static const size_t *const EXPECTED[4] = {FIRST, NEXT, BEST, WORST};
    static const size_t INTERNAL[4] = {559U, 559U, 433U, 659U};
    ProcessRequest processes[4];
    BatchResult results[BATCH_ALGORITHM_COUNT];
    size_t i;
    size_t algorithm;

    for (i = 0U; i < 4U; i++) {
        (void)snprintf(processes[i].process_id, sizeof(processes[i].process_id),
                       "P%zu", i + 1U);
        processes[i].size = SIZES[i];
    }
    assert(batch_run_all_from_blocks(BLOCKS, 5U, processes, 4U, results) ==
           MEMORY_OK);

    for (algorithm = 0U; algorithm < BATCH_ALGORITHM_COUNT; algorithm++) {
        const BatchResult *run = &results[algorithm];
        assert(run->error == MEMORY_OK);
        assert(run->internal_fragmentation_bytes == INTERNAL[algorithm]);
        for (i = 0U; i < 4U; i++) {
            if (EXPECTED[algorithm][i] == (size_t)-1) {
                assert(run->outcomes[i].status == MEMORY_NO_SUITABLE_BLOCK);
            } else {
                assert(run->outcomes[i].status == MEMORY_OK);
                assert(run->outcomes[i].start_address == EXPECTED[algorithm][i]);
                /* Khoi co dinh: cap nguyen khoi, khong tach. */
                assert(run->outcomes[i].allocated_size >= SIZES[i]);
            }
        }
    }
    for (i = 0U; i < BATCH_ALGORITHM_COUNT; i++) {
        batch_result_free(&results[i]);
    }
}

/* Thieu bo nho: tat ca deu that bai, khong co dia chi. */
static void test_not_enough_memory(void)
{
    ProcessRequest process;
    BatchResult results[BATCH_ALGORITHM_COUNT];
    size_t algorithm;

    (void)snprintf(process.process_id, sizeof(process.process_id), "BIG");
    process.size = 200U;
    assert(batch_run_all(100U, &process, 1U, results) == MEMORY_OK);
    for (algorithm = 0U; algorithm < BATCH_ALGORITHM_COUNT; algorithm++) {
        assert(results[algorithm].outcomes[0].status ==
               MEMORY_NO_SUITABLE_BLOCK);
        assert(results[algorithm].succeeded == 0U);
        assert(results[algorithm].failed == 1U);
        assert(results[algorithm].free_bytes == 100U);
        batch_result_free(&results[algorithm]);
    }
}

/* ID trung va kich thuoc 0 do tung thuat toan xu ly, khong lam hong batch. */
static void test_invalid_entries(void)
{
    ProcessRequest processes[2];
    BatchResult results[BATCH_ALGORITHM_COUNT];
    size_t algorithm;

    (void)snprintf(processes[0].process_id, sizeof(processes[0].process_id), "A");
    processes[0].size = 10U;
    (void)snprintf(processes[1].process_id, sizeof(processes[1].process_id), "A");
    processes[1].size = 20U;
    assert(batch_run_all(1000U, processes, 2U, results) == MEMORY_OK);
    for (algorithm = 0U; algorithm < BATCH_ALGORITHM_COUNT; algorithm++) {
        assert(results[algorithm].outcomes[0].status == MEMORY_OK);
        assert(results[algorithm].outcomes[1].status ==
               MEMORY_DUPLICATE_PROCESS);
        assert(results[algorithm].succeeded == 1U);
        assert(results[algorithm].failed == 1U);
        batch_result_free(&results[algorithm]);
    }

    processes[1].process_id[0] = 'B';
    processes[1].process_id[1] = '\0';
    processes[1].size = 0U;
    assert(batch_run_all(1000U, processes, 2U, results) == MEMORY_OK);
    for (algorithm = 0U; algorithm < BATCH_ALGORITHM_COUNT; algorithm++) {
        assert(results[algorithm].outcomes[1].status == MEMORY_INVALID_SIZE);
        batch_result_free(&results[algorithm]);
    }
}

/* Danh sach rong va doi so sai. */
static void test_empty_and_invalid_arguments(void)
{
    BatchResult results[BATCH_ALGORITHM_COUNT];
    ProcessRequest process;
    size_t algorithm;

    assert(batch_run_all(1000U, NULL, 0U, results) == MEMORY_OK);
    for (algorithm = 0U; algorithm < BATCH_ALGORITHM_COUNT; algorithm++) {
        assert(results[algorithm].error == MEMORY_OK);
        assert(results[algorithm].outcomes == NULL);
        assert(results[algorithm].process_count == 0U);
        assert(results[algorithm].succeeded == 0U);
        assert(results[algorithm].free_bytes == 1000U);
        batch_result_free(&results[algorithm]);
        batch_result_free(&results[algorithm]); /* goi lai khong sao */
    }

    (void)snprintf(process.process_id, sizeof(process.process_id), "A");
    process.size = 10U;
    assert(batch_run_all(0U, &process, 1U, results) == MEMORY_INVALID_SIZE);
    assert(batch_run_all(1000U, NULL, 1U, results) == MEMORY_INVALID_ARGUMENT);
    assert(batch_run_all(1000U, &process, 1U, NULL) == MEMORY_INVALID_ARGUMENT);
    assert(batch_run_all_from_blocks(NULL, 1U, &process, 1U, results) ==
           MEMORY_INVALID_ARGUMENT);
    {
        static const size_t BAD[2] = {100U, 0U};
        assert(batch_run_all_from_blocks(BAD, 2U, &process, 1U, results) ==
               MEMORY_INVALID_SIZE);
    }
    batch_result_free(NULL); /* an toan */
}

int main(void)
{
    test_dynamic_run();
    test_fixed_blocks_run();
    test_not_enough_memory();
    test_invalid_entries();
    test_empty_and_invalid_arguments();
    puts("Batch tests passed.");
    return 0;
}
