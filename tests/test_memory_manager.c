#include "allocation_algorithms.h"
#include "memory_manager.h"

#include <assert.h>
#include <stdio.h>

static void test_split_and_coalesce(void)
{
    MemoryManager manager = {0};
    assert(memory_manager_init(&manager, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "P1", 200U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "P2", 300U) == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "P1") == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "P2") == MEMORY_OK);
    assert(manager.head != NULL && manager.head->size == 1000U);
    assert(manager.head->status == BLOCK_FREE && manager.head->next == NULL);
    assert(memory_manager_validate(&manager));
    memory_manager_destroy(&manager);
}

static void test_independent_clones(void)
{
    MemoryManager original = {0};
    MemoryManager clone = {0};
    assert(memory_manager_init(&original, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&original, "P1", 250U) == MEMORY_OK);
    assert(memory_manager_clone(&original, &clone) == MEMORY_OK);
    assert(memory_manager_allocate_best_fit(&clone, "P2", 100U) == MEMORY_OK);
    assert(memory_manager_find_process(&original, "P2") == NULL);
    assert(memory_manager_find_process(&clone, "P2") != NULL);
    assert(memory_manager_validate(&original));
    assert(memory_manager_validate(&clone));
    memory_manager_destroy(&clone);
    memory_manager_destroy(&original);
}

static void test_algorithms(void)
{
    MemoryManager manager = {0};
    assert(memory_manager_init(&manager, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&manager, "B", 400U) == MEMORY_OK);
    assert(memory_manager_deallocate(&manager, "A") == MEMORY_OK);
    assert(memory_manager_allocate_best_fit(&manager, "C", 50U) == MEMORY_OK);
    assert(memory_manager_allocate_worst_fit(&manager, "D", 200U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&manager, "E", 1000U) ==
           MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_validate(&manager));
    memory_manager_destroy(&manager);
}

int main(void)
{
    test_split_and_coalesce();
    test_independent_clones();
    test_algorithms();
    puts("All memory manager tests passed.");
    return 0;
}
