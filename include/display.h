#ifndef DISPLAY_H
#define DISPLAY_H

#include "batch.h"
#include "memory_manager.h"

void display_memory(const MemoryManager *manager);
void display_memory_map(const MemoryManager *manager);
void display_processes(const MemoryManager *manager);
void display_statistics(const MemoryManager *manager);
void display_result(MemoryResult result);
void display_batch_results(const BatchResult results[BATCH_ALGORITHM_COUNT],
                           const ProcessRequest *processes,
                           size_t process_count);

#endif
