/* GD2: kiem tra ham cap phat dung chung va 4 thuat toan sau khi gom code. */
#include <assert.h>
#include <stdio.h>

#include "allocation_algorithms.h"
#include "memory_manager.h"

typedef MemoryResult (*AllocFn)(MemoryManager *, const char *, size_t);

static size_t start_of(const MemoryManager *m, const char *id)
{
    const MemoryBlock *b = memory_manager_find_process_block(m, id);
    assert(b != NULL);
    return b->start_address;
}

static void check_invariants(const MemoryManager *m)
{
    assert(m->statistics.allocation_requests ==
           m->statistics.successful_allocations +
           m->statistics.failed_allocations);
    assert(memory_manager_validate(m));
}

/*
 * Bo nho 1000. Cap A=100, B=200, C=50, D=300, E=100 roi giai phong B va D:
 *   [A 0-99][lo 200 @100][C 300-349][lo 300 @350][E 650-749][lo 250 @750]
 * Ca 4 thuat toan tao ra cung mot bo cuc vi luc cap chi co mot block trong.
 */
static void build_holes(MemoryManager *m, AllocFn alloc)
{
    assert(memory_manager_init(m, 1000U) == MEMORY_OK);
    assert(alloc(m, "A", 100U) == MEMORY_OK);
    assert(alloc(m, "B", 200U) == MEMORY_OK);
    assert(alloc(m, "C", 50U) == MEMORY_OK);
    assert(alloc(m, "D", 300U) == MEMORY_OK);
    assert(alloc(m, "E", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(m, "B") == MEMORY_OK);
    assert(memory_manager_deallocate(m, "D") == MEMORY_OK);
    assert(memory_manager_validate(m));
    assert(memory_manager_free_block_count(m) == 3U);
}

/* Yeu cau F=180: moi thuat toan chon mot lo khac nhau. */
static void run_f(AllocFn alloc, size_t expected_start, size_t expected_inspected)
{
    MemoryManager m;
    size_t before;
    build_holes(&m, alloc);
    before = m.statistics.inspected_blocks;
    assert(alloc(&m, "F", 180U) == MEMORY_OK);
    assert(start_of(&m, "F") == expected_start);
    assert(m.statistics.inspected_blocks - before == expected_inspected);
    check_invariants(&m);
    memory_manager_destroy(&m);
}

/* Sau F, yeu cau G=260: chi Worst Fit that bai vi no da chia nho lo 300. */
static void run_g(AllocFn alloc, bool expect_ok)
{
    MemoryManager m;
    build_holes(&m, alloc);
    assert(alloc(&m, "F", 180U) == MEMORY_OK);
    if (expect_ok) {
        assert(alloc(&m, "G", 260U) == MEMORY_OK);
        assert(start_of(&m, "G") == 350U);
        assert(m.statistics.failed_allocations == 0U);
    } else {
        assert(alloc(&m, "G", 260U) == MEMORY_NO_SUITABLE_BLOCK);
        assert(memory_manager_find_process(&m, "G") == NULL);
        assert(m.statistics.failed_allocations == 1U);
    }
    check_invariants(&m);
    memory_manager_destroy(&m);
}

static void test_four_algorithms_choose_different_holes(void)
{
    run_f(memory_manager_allocate_first_fit, 100U, 2U); /* lo dau tien du  */
    run_f(memory_manager_allocate_next_fit, 750U, 1U);  /* tiep tuc tu cuoi */
    run_f(memory_manager_allocate_best_fit, 100U, 6U);  /* lo vua khit nhat */
    run_f(memory_manager_allocate_worst_fit, 350U, 6U); /* lo lon nhat      */

    run_g(memory_manager_allocate_first_fit, true);
    run_g(memory_manager_allocate_next_fit, true);
    run_g(memory_manager_allocate_best_fit, true);
    run_g(memory_manager_allocate_worst_fit, false);
}

/* Bo chon block gia: luon tra NULL. */
static MemoryBlock *select_nothing(MemoryManager *manager, size_t size)
{
    (void)manager;
    (void)size;
    return NULL;
}

/* Bo chon block "Last Fit": chon block trong CUOI CUNG du lon.
 * Chung minh them thuat toan moi chi can viet mot ham chon block. */
static MemoryBlock *select_last_fit(MemoryManager *manager, size_t size)
{
    MemoryBlock *current;
    MemoryBlock *last = NULL;
    for (current = manager->head; current != NULL; current = current->next) {
        manager->statistics.inspected_blocks++;
        if (current->status == BLOCK_FREE && current->size >= size) {
            last = current;
        }
    }
    return last;
}

static void test_common_helper_arguments_and_counting(void)
{
    MemoryManager m;
    assert(memory_manager_init(&m, 500U) == MEMORY_OK);

    /* Doi so sai: khong dem gi ca. */
    assert(memory_manager_allocate_with(NULL, select_last_fit, "A", 10U) ==
           MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_allocate_with(&m, NULL, "A", 10U) ==
           MEMORY_INVALID_ARGUMENT);
    assert(m.statistics.allocation_requests == 0U);

    /* Thanh cong. */
    assert(memory_manager_allocate_with(&m, select_last_fit, "A", 100U) ==
           MEMORY_OK);
    /* ID trung, size 0, ID rong: moi yeu cau dem dung 1 lan that bai. */
    assert(memory_manager_allocate_with(&m, select_last_fit, "A", 10U) ==
           MEMORY_DUPLICATE_PROCESS);
    assert(memory_manager_allocate_with(&m, select_last_fit, "B", 0U) ==
           MEMORY_INVALID_SIZE);
    assert(memory_manager_allocate_with(&m, select_last_fit, "", 10U) ==
           MEMORY_INVALID_ARGUMENT);
    /* Bo chon tra NULL: khong co block phu hop. */
    assert(memory_manager_allocate_with(&m, select_nothing, "C", 10U) ==
           MEMORY_NO_SUITABLE_BLOCK);

    assert(m.statistics.allocation_requests == 5U);
    assert(m.statistics.successful_allocations == 1U);
    assert(m.statistics.failed_allocations == 4U);
    check_invariants(&m);
    memory_manager_destroy(&m);
}

static void test_custom_selector_last_fit(void)
{
    MemoryManager m;
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_with(&m, select_last_fit, "A", 100U) ==
           MEMORY_OK);
    assert(start_of(&m, "A") == 0U);
    assert(memory_manager_allocate_with(&m, select_last_fit, "B", 100U) ==
           MEMORY_OK);
    assert(start_of(&m, "B") == 100U);
    check_invariants(&m);
    memory_manager_destroy(&m);
}

static void test_failed_request_does_not_change_memory(void)
{
    MemoryManager m;
    AllocFn fns[4] = {memory_manager_allocate_first_fit,
                      memory_manager_allocate_next_fit,
                      memory_manager_allocate_best_fit,
                      memory_manager_allocate_worst_fit};
    int i;
    for (i = 0; i < 4; i++) {
        size_t free_before;
        build_holes(&m, fns[i]);
        free_before = memory_manager_free_bytes(&m);
        assert(fns[i](&m, "BIG", 9999U) == MEMORY_NO_SUITABLE_BLOCK);
        assert(memory_manager_free_bytes(&m) == free_before);
        assert(memory_manager_find_process(&m, "BIG") == NULL);
        check_invariants(&m);
        memory_manager_destroy(&m);
    }
}

int main(void)
{
    test_four_algorithms_choose_different_holes();
    test_common_helper_arguments_and_counting();
    test_custom_selector_last_fit();
    test_failed_request_does_not_change_memory();
    puts("Allocation common tests passed.");
    return 0;
}
