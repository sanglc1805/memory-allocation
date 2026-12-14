#include "memory_manager.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/*
 * A valid id is not NULL, not empty and fits in the id field of a block.
 * An id longer than PROCESS_ID_MAX would be silently cut when stored, so it
 * could never be found again (the process could not be freed) and two
 * different long ids could collide. Such ids are rejected instead.
 */
static bool valid_process_id(const char *process_id)
{
    return process_id != NULL && process_id[0] != '\0' &&
           strlen(process_id) <= PROCESS_ID_MAX;
}

/* True only if block is really one of the blocks of this manager. */
static bool block_in_list(const MemoryManager *manager, const MemoryBlock *block)
{
    const MemoryBlock *current;
    for (current = manager->head; current != NULL; current = current->next) {
        if (current == block) {
            return true;
        }
    }
    return false;
}

MemoryResult memory_manager_init(MemoryManager *manager, size_t total_memory)
{
    MemoryBlock *initial_block;

    if (manager == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }
    if (total_memory == 0U) {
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
    manager->allow_split = true;
    return MEMORY_OK;
}

MemoryResult memory_manager_init_from_blocks(MemoryManager *manager,
                                             const size_t *block_sizes,
                                             size_t block_count)
{
    MemoryBlock *head = NULL;
    MemoryBlock *tail = NULL;
    size_t total = 0U;
    size_t i;

    if (manager == NULL || block_sizes == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }
    if (block_count == 0U) {
        return MEMORY_INVALID_SIZE;
    }
    /* Check every size first, so nothing is created for invalid input. */
    for (i = 0U; i < block_count; i++) {
        if (block_sizes[i] == 0U || total > SIZE_MAX - block_sizes[i]) {
            return MEMORY_INVALID_SIZE;
        }
        total += block_sizes[i];
    }

    /* Build the whole list first. The manager changes only if all succeed. */
    total = 0U;
    for (i = 0U; i < block_count; i++) {
        MemoryBlock *block = memory_block_create(total, block_sizes[i],
                                                 BLOCK_FREE, NULL);
        if (block == NULL) {
            memory_block_destroy_list(head);
            return MEMORY_ALLOCATION_FAILED;
        }
        if (head == NULL) {
            head = block;
        } else {
            tail->next = block;
        }
        tail = block;
        total += block_sizes[i];
    }

    manager->total_memory = total;
    manager->head = head;
    manager->process_head = NULL;
    manager->next_search_address = 0U;
    manager->next_search_initialized = false;
    statistics_reset(&manager->statistics);
    manager->allow_split = false;
    return MEMORY_OK;
}

MemoryResult memory_manager_reset(MemoryManager *manager)
{
    MemoryBlock *new_head = NULL;
    MemoryBlock *tail = NULL;
    size_t start = 0U;

    if (manager == NULL || manager->total_memory == 0U || manager->head == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }
    /*
     * Build the replacement first so malloc failure does not damage the old
     * state. Fixed partitions never change size, so the original block layout
     * is rebuilt from the current list. Variable partitions become one block.
     */
    if (manager->allow_split) {
        new_head = memory_block_create(0U, manager->total_memory,
                                       BLOCK_FREE, NULL);
        if (new_head == NULL) {
            return MEMORY_ALLOCATION_FAILED;
        }
    } else {
        const MemoryBlock *current;
        for (current = manager->head; current != NULL; current = current->next) {
            MemoryBlock *block = memory_block_create(start, current->size,
                                                     BLOCK_FREE, NULL);
            if (block == NULL) {
                memory_block_destroy_list(new_head);
                return MEMORY_ALLOCATION_FAILED;
            }
            if (new_head == NULL) {
                new_head = block;
            } else {
                tail->next = block;
            }
            tail = block;
            start += current->size;
        }
    }
    memory_block_destroy_list(manager->head);
    process_destroy_list(manager->process_head);
    manager->head = new_head;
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
    clone->allow_split = source->allow_split;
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
    size_t allocated_size;
    MemoryResult result;

    if (manager == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }

    /* Step 1: validate before touching any state. */
    if (block == NULL || !valid_process_id(process_id) ||
        !block_in_list(manager, block)) {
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

    /*
     * Variable partitions: the block is cut to the requested size and the rest
     * becomes a new free block. Fixed partitions: the process takes the whole
     * block and the unused part is internal fragmentation.
     */
    allocated_size = manager->allow_split ? requested_size : block->size;

    /* Step 2: create every new object first. */
    process = process_create(process_id, requested_size, allocated_size,
                             block->start_address);
    if (process == NULL) {
        result = MEMORY_ALLOCATION_FAILED;
        goto fail;
    }
    remainder_size = manager->allow_split ? block->size - requested_size : 0U;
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
    block->size = allocated_size;
    block->status = BLOCK_USED;
    strncpy(block->process_id, process_id, PROCESS_ID_MAX);
    block->process_id[PROCESS_ID_MAX] = '\0';
    append_process(manager, process);

    manager->statistics.successful_allocations++;
    manager->statistics.total_allocated_bytes += allocated_size;
    manager->statistics.internal_fragmentation_bytes +=
        allocated_size - requested_size;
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
    /* Fixed partitions never change size, so free blocks are never merged. */
    if (manager == NULL || !manager->allow_split) {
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
            manager->statistics.internal_fragmentation_bytes -=
                removed->allocated_size - removed->requested_size;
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

/* True if address lies strictly inside a block (not on a block boundary). */
static bool address_splits_block(const MemoryManager *manager, size_t address)
{
    const MemoryBlock *current;
    for (current = manager->head; current != NULL; current = current->next) {
        size_t block_end = current->start_address + current->size;
        if (address > current->start_address && address < block_end) {
            return true;
        }
    }
    return false;
}

/*
 * Cut the FREE block that contains address into two blocks. The right part is
 * the spare block, created in advance by the caller, so this step cannot fail.
 */
static void split_free_block_with_spare(MemoryManager *manager, size_t address,
                                        MemoryBlock *spare)
{
    MemoryBlock *current;
    for (current = manager->head; current != NULL; current = current->next) {
        size_t block_end = current->start_address + current->size;
        if (address > current->start_address && address < block_end) {
            spare->start_address = address;
            spare->size = block_end - address;
            spare->status = BLOCK_FREE;
            spare->process_id[0] = '\0';
            spare->next = current->next;
            current->next = spare;
            current->size = address - current->start_address;
            return;
        }
    }
}

MemoryResult memory_manager_reserve_range(MemoryManager *manager,
                                          size_t start_address, size_t size)
{
    MemoryBlock *current;
    MemoryBlock *spare_start = NULL;
    MemoryBlock *spare_end = NULL;
    size_t end_address;
    size_t cursor;

    if (manager == NULL) {
        return MEMORY_INVALID_ARGUMENT;
    }
    if (size == 0U || start_address >= manager->total_memory ||
        size > manager->total_memory - start_address) {
        return MEMORY_INVALID_SIZE;
    }
    end_address = start_address + size;

    /* Fixed partitions are never cut: the range must cover whole blocks. */
    if (!manager->allow_split &&
        (address_splits_block(manager, start_address) ||
         address_splits_block(manager, end_address))) {
        return MEMORY_INVALID_ARGUMENT;
    }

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

    /* Create the (at most two) new blocks BEFORE changing the list, so a
     * failure here leaves the memory exactly as it was. */
    if (address_splits_block(manager, start_address)) {
        spare_start = memory_block_create(start_address, 1U, BLOCK_FREE, NULL);
        if (spare_start == NULL) {
            return MEMORY_ALLOCATION_FAILED;
        }
    }
    if (address_splits_block(manager, end_address)) {
        spare_end = memory_block_create(end_address, 1U, BLOCK_FREE, NULL);
        if (spare_end == NULL) {
            free(spare_start); /* NULL-safe */
            return MEMORY_ALLOCATION_FAILED;
        }
    }

    /* Commit: nothing below can fail. */
    if (spare_start != NULL) {
        split_free_block_with_spare(manager, start_address, spare_start);
    }
    if (spare_end != NULL) {
        split_free_block_with_spare(manager, end_address, spare_end);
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

/*
 * Check that the whole memory is consistent. Returns false if any rule is broken:
 *  - blocks start at 0, touch each other, have size > 0 and add up to total_memory
 *  - variable partitions only: no two FREE blocks are neighbours (they must
 *    have been coalesced); in this mode a process uses exactly the requested size
 *  - only USED blocks have a process id
 *  - every USED block has exactly one Process record with the same id, start
 *    address and size, and there are no other Process records
 *  - the next-fit position is inside the memory
 *  - total_allocated_bytes equals the bytes of the USED blocks
 *  - internal_fragmentation_bytes equals the sum of (allocated - requested)
 */
bool memory_manager_validate(const MemoryManager *manager)
{
    const MemoryBlock *current;
    const MemoryBlock *block;
    const Process *process;
    const Process *other;
    size_t total = 0U;
    size_t used_total = 0U;
    size_t used_blocks = 0U;
    size_t process_count = 0U;
    size_t internal_total = 0U;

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
        if (manager->allow_split && current->next != NULL &&
            current->status == BLOCK_FREE && current->next->status == BLOCK_FREE) {
            return false;
        }
        if (current->status == BLOCK_USED) {
            if (current->process_id[0] == '\0') {
                return false;
            }
            used_total += current->size;
            used_blocks++;
        } else if (current->process_id[0] != '\0') {
            return false;
        }
        total += current->size;
    }
    if (total != manager->total_memory) {
        return false;
    }
    for (process = manager->process_head; process != NULL;
         process = process->next) {
        process_count++;
        block = memory_manager_find_process_block(manager, process->process_id);
        if (block == NULL || block->start_address != process->start_address ||
            block->size != process->allocated_size ||
            process->requested_size == 0U ||
            process->requested_size > process->allocated_size ||
            (manager->allow_split &&
             process->requested_size != process->allocated_size)) {
            return false;
        }
        internal_total += process->allocated_size - process->requested_size;
        for (other = manager->process_head; other != process; other = other->next) {
            if (strcmp(other->process_id, process->process_id) == 0) {
                return false; /* duplicate process id */
            }
        }
    }
    if (process_count != used_blocks) {
        return false;
    }
    if (manager->next_search_initialized &&
        manager->next_search_address > manager->total_memory) {
        return false;
    }
    return manager->statistics.total_allocated_bytes == used_total &&
           manager->statistics.internal_fragmentation_bytes == internal_total;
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
