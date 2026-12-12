/* GD1: kiem tra thong ke cap phat duoc dem dung mot lan. */
#include <assert.h>
#include <stdio.h>

#include "allocation_algorithms.h"
#include "memory_manager.h"

static void check_counts_match(const MemoryManager *m)
{
    assert(m->statistics.allocation_requests ==
           m->statistics.successful_allocations +
           m->statistics.failed_allocations);
}

static void test_menu_scenario(void)
{
    MemoryManager m;
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);

    assert(memory_manager_allocate_first_fit(&m, "P1", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "P2", 300U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "P3", 200U) == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "P2") == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "P4", 250U) == MEMORY_OK);
    assert(memory_manager_validate(&m));
    assert(memory_manager_deallocate(&m, "P4") == MEMORY_OK);
    assert(memory_manager_validate(&m));
    assert(memory_manager_deallocate(&m, "P9") == MEMORY_PROCESS_NOT_FOUND);
    assert(memory_manager_allocate_first_fit(&m, "P5", 5000U) ==
           MEMORY_NO_SUITABLE_BLOCK);

    assert(m.statistics.allocation_requests == 5U);
    assert(m.statistics.successful_allocations == 4U);
    assert(m.statistics.failed_allocations == 1U);
    assert(m.statistics.successful_deallocations == 2U);
    assert(m.statistics.inspected_blocks == 12U);
    assert(memory_manager_used_bytes(&m) == 300U);
    assert(memory_manager_free_bytes(&m) == 700U);
    check_counts_match(&m);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

static void test_invalid_requests_counted_once(void)
{
    MemoryManager m;
    assert(memory_manager_init(&m, 500U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "A", 50U) ==
           MEMORY_DUPLICATE_PROCESS);
    assert(memory_manager_allocate_first_fit(&m, "B", 0U) == MEMORY_INVALID_SIZE);
    assert(memory_manager_allocate_first_fit(&m, "", 10U) ==
           MEMORY_INVALID_ARGUMENT);

    assert(m.statistics.allocation_requests == 4U);
    assert(m.statistics.successful_allocations == 1U);
    assert(m.statistics.failed_allocations == 3U);
    check_counts_match(&m);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

/* Goi truc tiep allocate_from_block khi that bai: dem failed, khong doi bo nho. */
static void test_allocate_from_block_failure_counts_and_keeps_state(void)
{
    MemoryManager m;
    size_t blocks_before;
    assert(memory_manager_init(&m, 400U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK);
    blocks_before = memory_manager_used_block_count(&m) +
                    memory_manager_free_block_count(&m);

    /* m.head dang la block USED cua A */
    assert(memory_manager_allocate_from_block(&m, m.head, "X", 10U) ==
           MEMORY_NO_SUITABLE_BLOCK);
    /* block FREE nhung qua nho */
    assert(memory_manager_allocate_from_block(&m, m.head->next, "X", 9999U) ==
           MEMORY_NO_SUITABLE_BLOCK);

    assert(m.statistics.successful_allocations == 1U);
    assert(m.statistics.failed_allocations == 2U);
    assert(memory_manager_used_block_count(&m) +
           memory_manager_free_block_count(&m) == blocks_before);
    assert(memory_manager_find_process(&m, "X") == NULL);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

int main(void)
{
    test_menu_scenario();
    test_invalid_requests_counted_once();
    test_allocate_from_block_failure_counts_and_keeps_state();
    puts("Core statistics tests passed.");
    return 0;
}
