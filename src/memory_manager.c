#include "memory_manager.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static bool valid_process_id(const char *process_id)
{
    return process_id != NULL && process_id[0] != '\0';
}

MemoryResult memory_manager_init(MemoryManager *manager, size_t total_memory)
{
    MemoryBlock *initial_block;

    if (manager == NULL || total_memory == 0U) {
        return MEMORY_INVALID_SIZE;
    }

    initial_block = memory_block_create(0U, total_memory, BLOCK_FREE, NULL);
    if (initial_block == NULL) {
        return MEMORY_ALLOCATION_FAILED;
    }

    manager->total_memory = total_memory;
    manager->head = initial_block;
    manager->process_head = NULL;
    manager->next_search_address = 0U;
    manager->next_search_initialized = false;
    statistics_reset(&manager->statistics);
    return MEMORY_OK;
}

void memory_manager_destroy(MemoryManager *manager)
{
    if (manager == NULL) {
        return;
    }
    memory_block_destroy_list(manager->head);
    process_destroy_list(manager->process_head);
    *manager = (MemoryManager){0};
}

static bool append_block_copy(MemoryBlock **head, MemoryBlock **tail,
                              const MemoryBlock *source)
{
    MemoryBlock *copy = memory_block_create(source->start_address, source->size,
                                            source->status, source->process_id);
    if (copy == NULL) {
        return false;
    }
    if (*head == NULL) {
        *head = copy;
    } else {
        (*tail)->next = copy;
    }
    *tail = copy;
    return true;
}

static bool append_process_copy(Process **head, Process **tail,
                                const Process *source)
{
    Process *copy = process_create(source->process_id, source->requested_size,
                                   source->allocated_size, source->start_address);
    if (copy == NULL) {
        return false;
    }
    if (*head == NULL) {
        *head = copy;
    } else {
        (*tail)->next = copy;
    }
    *tail = copy;
    return true;
}

MemoryResult memory_manager_clone(const MemoryManager *source,
                                  MemoryManager *clone)
{
    MemoryBlock *block_tail = NULL;
    Process *process_tail = NULL;
    const MemoryBlock *source_block;
    const Process *source_process;

    if (source == NULL || clone == NULL || source == clone) {
        return MEMORY_INVALID_ARGUMENT;
    }
    *clone = (MemoryManager){0};
    clone->total_memory = source->total_memory;
    clone->next_search_address = source->next_search_address;
    clone->next_search_initialized = source->next_search_initialized;
    clone->statistics = source->statistics;

    for (source_block = source->head; source_block != NULL;
         source_block = source_block->next) {
        if (!append_block_copy(&clone->head, &block_tail, source_block)) {
            memory_manager_destroy(clone);
            return MEMORY_ALLOCATION_FAILED;
        }
    }
    for (source_process = source->process_head; source_process != NULL;
         source_process = source_process->next) {
        if (!append_process_copy(&clone->process_head, &process_tail,
                                 source_process)) {
            memory_manager_destroy(clone);
            return MEMORY_ALLOCATION_FAILED;
        }
    }
    return MEMORY_OK;
}

MemoryBlock *memory_manager_find_process_block(const MemoryManager *manager,
                                               const char *process_id)
{
    MemoryBlock *current;
    if (manager == NULL || !valid_process_id(process_id)) {
        return NULL;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        if (current->status == BLOCK_USED &&
            strcmp(current->process_id, process_id) == 0) {
            return current;
        }
    }
    return NULL;
}

Process *memory_manager_find_process(const MemoryManager *manager,
                                     const char *process_id)
{
    Process *current;
    if (manager == NULL || !valid_process_id(process_id)) {
        return NULL;
    }
    for (current = manager->process_head; current != NULL;
         current = current->next) {
        if (strcmp(current->process_id, process_id) == 0) {
            return current;
        }
    }
    return NULL;
}

MemoryResult memory_manager_validate_allocation_request(const MemoryManager *manager,
                                                        const char *process_id,
                                                        size_t requested_size)
{
    if (manager == NULL || !valid_process_id(process_id)) {
        return MEMORY_INVALID_ARGUMENT;
    }
    if (requested_size == 0U) {
        return MEMORY_INVALID_SIZE;
    }
    if (memory_manager_find_process(manager, process_id) != NULL) {
        return MEMORY_DUPLICATE_PROCESS;
    }
    return MEMORY_OK;
}

static void append_process(MemoryManager *manager, Process *process)
{
    Process **tail = &manager->process_head;
    while (*tail != NULL) {
        tail = &(*tail)->next;
    }
    *tail = process;
}

/*
 * Allocate requested_size bytes from a FREE block chosen by an algorithm.
 *
 * The caller (the First/Next/Best/Worst Fit wrapper) counts the request in
 * allocation_requests. This function counts the outcome exactly once:
 * successful_allocations on success, failed_allocations on any error.
 *
 * Order of work: 1) validate, 2) create every new object, 3) modify the list.
 * Step 3 cannot fail, so an error never leaves the memory half-modified.
 */
MemoryResult memory_manager_allocate_from_block(MemoryManager *manager,
                                                MemoryBlock *block,
                                                const char *process_id,
                                                size_t requested_size)
{
    Process *process = NULL;
    MemoryBlock *remainder = NULL;
    size_t remainder_size;
    MemoryResult result;

    if (manager == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }

    /* Step 1: validate before touching any state. */
    if (block == NULL || !valid_process_id(process_id)) {
        result = MEMORY_INVALID_ARGUMENT;
        goto fail;
    }
    if (requested_size == 0U) {
        result = MEMORY_INVALID_SIZE;
        goto fail;
    }
    if (block->status != BLOCK_FREE || block->size < requested_size) {
        result = MEMORY_NO_SUITABLE_BLOCK;
        goto fail;
    }
    if (memory_manager_find_process(manager, process_id) != NULL) {
        result = MEMORY_DUPLICATE_PROCESS;
        goto fail;
    }

    /* Step 2: create every new object first. */
    process = process_create(process_id, requested_size, requested_size,
                             block->start_address);
    if (process == NULL) {
        result = MEMORY_ALLOCATION_FAILED;
        goto fail;
    }
    remainder_size = block->size - requested_size;
    if (remainder_size > 0U) {
        remainder = memory_block_create(block->start_address + requested_size,
                                        remainder_size, BLOCK_FREE, NULL);
        if (remainder == NULL) {
            result = MEMORY_ALLOCATION_FAILED;
            goto fail;
        }
    }

    /* Step 3: commit. Nothing below can fail. */
    if (remainder != NULL) {
        remainder->next = block->next;
        block->next = remainder;
        manager->statistics.split_operations++;
    }
    block->size = requested_size;
    block->status = BLOCK_USED;
    strncpy(block->process_id, process_id, PROCESS_ID_MAX);
    block->process_id[PROCESS_ID_MAX] = '\0';
    append_process(manager, process);

    manager->statistics.successful_allocations++;
    manager->statistics.total_allocated_bytes += requested_size;
    if (manager->next_search_address > SIZE_MAX - requested_size) {
        manager->next_search_address = 0U;
    } else {
        manager->next_search_address = block->start_address + requested_size;
    }
    manager->next_search_initialized = true;
    return MEMORY_OK;

fail:
    free(process); /* NULL-safe; remainder is never created before this point */
    manager->statistics.failed_allocations++;
    return result;
}

size_t memory_manager_coalesce_free_blocks(MemoryManager *manager)
{
    MemoryBlock *current;
    size_t merged = 0U;
    if (manager == NULL) {
        return 0U;
    }
    current = manager->head;
    while (current != NULL && current->next != NULL) {
        if (current->status == BLOCK_FREE &&
            current->next->status == BLOCK_FREE) {
            MemoryBlock *next = current->next;
            current->size += next->size;
            current->next = next->next;
            free(next);
            merged++;
            manager->statistics.coalescing_operations++;
        } else {
            current = current->next;
        }
    }
    return merged;
}

MemoryResult memory_manager_deallocate(MemoryManager *manager,
                                       const char *process_id)
{
    MemoryBlock *block;
    Process **process_link;
    size_t released_size;

    if (manager == NULL || !valid_process_id(process_id)) {
        return MEMORY_INVALID_ARGUMENT;
    }
    manager->statistics.deallocation_requests++;
    block = memory_manager_find_process_block(manager, process_id);
    if (block == NULL) {
        return MEMORY_PROCESS_NOT_FOUND;
    }

    released_size = block->size;
    block->status = BLOCK_FREE;
    block->process_id[0] = '\0';
    process_link = &manager->process_head;
    while (*process_link != NULL) {
        if (strcmp((*process_link)->process_id, process_id) == 0) {
            Process *removed = *process_link;
            *process_link = removed->next;
            free(removed);
            break;
        }
        process_link = &(*process_link)->next;
    }
    (void)memory_manager_coalesce_free_blocks(manager);
    manager->statistics.successful_deallocations++;
    manager->statistics.total_allocated_bytes -= released_size;
    return MEMORY_OK;
}

/* Split a block at an internal address without changing its status. */
static MemoryResult split_block_at(MemoryManager *manager, size_t address)
{
    MemoryBlock *current;

    if (address == 0U || address >= manager->total_memory) {
        return MEMORY_OK;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        size_t block_end = current->start_address + current->size;
        if (address == current->start_address || address == block_end) {
            return MEMORY_OK;
        }
        if (address > current->start_address && address < block_end) {
            MemoryBlock *right = memory_block_create(
                address, block_end - address, current->status,
                current->status == BLOCK_USED ? current->process_id : NULL);
            if (right == NULL) {
                return MEMORY_ALLOCATION_FAILED;
            }
            right->next = current->next;
            current->next = right;
            current->size = address - current->start_address;
            return MEMORY_OK;
        }
    }
    return MEMORY_INCONSISTENT_STATE;
}

MemoryResult memory_manager_reserve_range(MemoryManager *manager,
                                          size_t start_address, size_t size)
{
    MemoryBlock *current;
    size_t end_address;
    size_t cursor;

    if (manager == NULL || size == 0U || start_address >= manager->total_memory ||
        size > manager->total_memory - start_address) {
        return MEMORY_INVALID_SIZE;
    }
    end_address = start_address + size;

    /* Validate the complete range before modifying the linked list. */
    cursor = start_address;
    while (cursor < end_address) {
        bool found = false;
        for (current = manager->head; current != NULL; current = current->next) {
            size_t block_end = current->start_address + current->size;
            if (cursor >= current->start_address && cursor < block_end) {
                size_t next_cursor = block_end < end_address ? block_end : end_address;
                if (current->status != BLOCK_FREE) {
                    return MEMORY_NO_SUITABLE_BLOCK;
                }
                cursor = next_cursor;
                found = true;
                break;
            }
        }
        if (!found) {
            return MEMORY_INCONSISTENT_STATE;
        }
    }

    if (split_block_at(manager, start_address) != MEMORY_OK ||
        split_block_at(manager, end_address) != MEMORY_OK) {
        return MEMORY_ALLOCATION_FAILED;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        if (current->start_address >= start_address &&
            current->start_address < end_address) {
            current->status = BLOCK_RESERVED;
            current->process_id[0] = '\0';
        }
    }
    return MEMORY_OK;
}

bool memory_manager_validate(const MemoryManager *manager)
{
    const MemoryBlock *current;
    const Process *process;
    size_t total = 0U;

    if (manager == NULL || manager->total_memory == 0U || manager->head == NULL ||
        manager->head->start_address != 0U) {
        return false;
    }
    for (current = manager->head; current != NULL; current = current->next) {
        if (current->size == 0U || current->start_address != total ||
            (current->status != BLOCK_FREE && current->status != BLOCK_USED &&
             current->status != BLOCK_RESERVED) ||
            total > SIZE_MAX - current->size) {
            return false;
        }
        if (current->next != NULL && current->status == BLOCK_FREE &&
            current->next->status == BLOCK_FREE) {
            return false;
        }
        total += current->size;
    }
    if (total != manager->total_memory) {
        return false;
    }
    for (process = manager->process_head; process != NULL;
         process = process->next) {
        if (memory_manager_find_process_block(manager, process->process_id) == NULL) {
            return false;
        }
    }
    return true;
}

size_t memory_manager_used_bytes(const MemoryManager *manager)
{
    const MemoryBlock *current;
    size_t total = 0U;
    if (manager == NULL) return 0U;
    for (current = manager->head; current != NULL; current = current->next)
        if (current->status == BLOCK_USED) total += current->size;
    return total;
}

size_t memory_manager_free_bytes(const MemoryManager *manager)
{
    if (manager == NULL) return 0U;
    return manager->total_memory - memory_manager_used_bytes(manager) -
           memory_manager_reserved_bytes(manager);
}

size_t memory_manager_reserved_bytes(const MemoryManager *manager)
{
    const MemoryBlock *current;
    size_t total = 0U;
    if (manager == NULL) return 0U;
    for (current = manager->head; current != NULL; current = current->next)
        if (current->status == BLOCK_RESERVED) total += current->size;
    return total;
}

size_t memory_manager_largest_free_block(const MemoryManager *manager)
{
    const MemoryBlock *current;
    size_t largest = 0U;
    if (manager == NULL) return 0U;
    for (current = manager->head; current != NULL; current = current->next)
        if (current->status == BLOCK_FREE && current->size > largest)
            largest = current->size;
    return largest;
}

size_t memory_manager_free_block_count(const MemoryManager *manager)
{
    const MemoryBlock *current;
    size_t count = 0U;
    if (manager == NULL) return 0U;
    for (current = manager->head; current != NULL; current = current->next)
        if (current->status == BLOCK_FREE) count++;
    return count;
}

size_t memory_manager_used_block_count(const MemoryManager *manager)
{
    const MemoryBlock *current;
    size_t count = 0U;
    if (manager == NULL) return 0U;
    for (current = manager->head; current != NULL; current = current->next)
        if (current->status == BLOCK_USED) count++;
    return count;
}

size_t memory_manager_reserved_block_count(const MemoryManager *manager)
{
    const MemoryBlock *current;
    size_t count = 0U;
    if (manager == NULL) return 0U;
    for (current = manager->head; current != NULL; current = current->next)
        if (current->status == BLOCK_RESERVED) count++;
    return count;
}
