#ifndef BATCH_H
#define BATCH_H

#include <stddef.h>

#include "allocation_algorithms.h"
#include "memory_manager.h"

#define BATCH_ALGORITHM_COUNT 4U

/* Mot tien trinh can cap phat, do nguoi dung nhap hoac test tao. */
typedef struct {
    char process_id[PROCESS_ID_MAX + 1U];
    size_t size;
} ProcessRequest;

/* Ket qua cap phat cua mot tien trinh trong mot thuat toan. */
typedef struct {
    MemoryResult status;
    size_t start_address;  /* chi dung khi status == MEMORY_OK */
    size_t allocated_size; /* chi dung khi status == MEMORY_OK */
    size_t inspected_blocks;
} BatchOutcome;

/* Ket qua cua mot thuat toan tren toan bo danh sach tien trinh. */
typedef struct {
    AlgorithmType algorithm;
    BatchOutcome *outcomes; /* process_count phan tu, hoac NULL */
    size_t process_count;
    size_t succeeded;
    size_t failed;
    size_t inspected_blocks;
    size_t free_bytes;
    size_t largest_free_block;
    size_t internal_fragmentation_bytes;
    MemoryResult error; /* MEMORY_OK neu thuat toan chay xong */
} BatchResult;

/*
 * Chay lan luot First Fit, Next Fit, Best Fit, Worst Fit tren cung mot danh
 * sach tien trinh, moi thuat toan bat dau tu bo nho TRONG co total_memory KB.
 * results[i] tuong ung voi BATCH_ALGORITHMS[i] (First, Next, Best, Worst).
 * Goi batch_result_free cho tung phan tu sau khi dung xong.
 */
MemoryResult batch_run_all(size_t total_memory,
                           const ProcessRequest *processes,
                           size_t process_count,
                           BatchResult results[BATCH_ALGORITHM_COUNT]);

/*
 * Nhu batch_run_all nhung chay o che do phan vung co dinh voi cac khoi cho
 * truoc. Tong bo nho la tong cac khoi.
 */
MemoryResult batch_run_all_from_blocks(const size_t *block_sizes,
                                       size_t block_count,
                                       const ProcessRequest *processes,
                                       size_t process_count,
                                       BatchResult results[BATCH_ALGORITHM_COUNT]);

/* Tra cac mang dong ma batch_run_all da cap phat. An toan voi NULL. */
void batch_result_free(BatchResult *result);

#endif
