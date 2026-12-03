#ifndef DISPLAY_H
#define DISPLAY_H

#include "memory_manager.h"

void display_memory(const MemoryManager *manager);
void display_memory_map(const MemoryManager *manager);
void display_statistics(const MemoryManager *manager);
void display_result(MemoryResult result);

#endif
