#include "allocation_algorithms.h"
#include "memory_manager.h"

#include <assert.h>
#include <stdio.h>

static MemoryBlock *block_for(const MemoryManager *manager, const char *id)
{
    return memory_manager_find_process_block(manager, id);
}

static void test_first_fit(void)
{
    MemoryManager manager = {0};
    assert(memory_manager_init(&manager, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "B", 300U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "C", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "A") == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "C") == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "D", 80U) == MEMORY_OK);
    assert(block_for(&manager, "D")->start_address == 0U);
    assert(block_for(&manager, "D")->size == 80U);
    assert(memory_manager_validate(&manager));
    memory_manager_destroy(&manager);
}

static void test_best_and_worst_fit(void)
{
    MemoryManager best = {0};
    MemoryManager worst = {0};

    assert(memory_manager_init(&best, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&best, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&best, "B", 300U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&best, "C", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(&best, "A") == MEMORY_OK);
    assert(memory_manager_deallocate(&best, "C") == MEMORY_OK);
    assert(memory_manager_allocate_best_fit(&best, "D", 120U) == MEMORY_OK);
    assert(block_for(&best, "D")->start_address == 400U);
    assert(memory_manager_validate(&best));

    assert(memory_manager_init(&worst, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&worst, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&worst, "B", 300U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&worst, "C", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(&worst, "A") == MEMORY_OK);
    assert(memory_manager_deallocate(&worst, "C") == MEMORY_OK);
    assert(memory_manager_allocate_worst_fit(&worst, "D", 80U) == MEMORY_OK);
    assert(block_for(&worst, "D")->start_address == 400U);
    assert(memory_manager_validate(&worst));

    memory_manager_destroy(&best);
    memory_manager_destroy(&worst);
}

static void test_next_fit_after_split_and_coalesce(void)
{
    MemoryManager manager = {0};
    assert(memory_manager_init(&manager, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&manager, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&manager, "B", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "A") == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&manager, "C", 80U) == MEMORY_OK);
    assert(block_for(&manager, "C")->start_address == 200U);
    assert(memory_manager_deallocate(&manager, "B") == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "C") == MEMORY_OK);
    assert(memory_manager_validate(&manager));
    assert(manager.head->size == 1000U && manager.head->next == NULL);
    assert(memory_manager_allocate_next_fit(&manager, "D", 1000U) == MEMORY_OK);
    assert(block_for(&manager, "D")->start_address == 0U);
    assert(block_for(&manager, "D")->size == 1000U);
    memory_manager_destroy(&manager);
}

static void test_exact_size_and_fragmentation(void)
{
    MemoryManager manager = {0};
    assert(memory_manager_init(&manager, 500U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "B", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "C", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "X", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "A") == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "C") == MEMORY_OK);
    assert(memory_manager_free_bytes(&manager) == 300U);
    assert(memory_manager_largest_free_block(&manager) == 100U);
    assert(memory_manager_allocate_first_fit(&manager, "D", 150U) ==
           MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_allocate_first_fit(&manager, "E", 100U) == MEMORY_OK);
    assert(block_for(&manager, "E")->start_address == 0U);
    assert(memory_manager_validate(&manager));
    memory_manager_destroy(&manager);
}

static void test_clone_is_independent(void)
{
    MemoryManager original = {0};
    MemoryManager clone = {0};
    assert(memory_manager_init(&original, 600U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&original, "A", 100U) == MEMORY_OK);
    assert(memory_manager_clone(&original, &clone) == MEMORY_OK);
    assert(memory_manager_allocate_best_fit(&clone, "B", 200U) == MEMORY_OK);
    assert(memory_manager_find_process(&original, "B") == NULL);
    assert(memory_manager_find_process(&clone, "B") != NULL);
    assert(memory_manager_deallocate(&clone, "A") == MEMORY_OK);
    assert(memory_manager_find_process(&original, "A") != NULL);
    assert(memory_manager_validate(&original));
    assert(memory_manager_validate(&clone));
    memory_manager_destroy(&clone);
    memory_manager_destroy(&original);
}

static void test_invalid_requests(void)
{
    MemoryManager manager = {0};
    assert(memory_manager_init(&manager, 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "A", 0U) ==
           MEMORY_INVALID_SIZE);
    assert(memory_manager_allocate_first_fit(&manager, "A", 101U) ==
           MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_allocate_first_fit(&manager, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "A", 1U) ==
           MEMORY_DUPLICATE_PROCESS);
    assert(memory_manager_deallocate(&manager, "MISSING") ==
           MEMORY_PROCESS_NOT_FOUND);
    assert(memory_manager_validate(&manager));
    memory_manager_destroy(&manager);
}

static void test_reserved_blocks(void)
{
    MemoryManager manager = {0};
    assert(memory_manager_init(&manager, 500U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&manager, 100U, 100U) == MEMORY_OK);
    assert(memory_manager_reserved_bytes(&manager) == 100U);
    assert(memory_manager_free_bytes(&manager) == 400U);
    assert(memory_manager_allocate_first_fit(&manager, "A", 450U) ==
           MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_allocate_first_fit(&manager, "B", 100U) == MEMORY_OK);
    assert(block_for(&manager, "B")->start_address == 0U);
    assert(memory_manager_validate(&manager));
    memory_manager_destroy(&manager);
}

int main(void)
{
    test_first_fit();
    test_best_and_worst_fit();
    test_next_fit_after_split_and_coalesce();
    test_exact_size_and_fragmentation();
    test_clone_is_independent();
    test_invalid_requests();
    test_reserved_blocks();
    puts("Comprehensive tests passed.");
    return 0;
}
