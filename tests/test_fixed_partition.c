/*
 * GD4: che do phan vung co dinh (fixed partition).
 * Bai kinh dien: cac khoi 100, 500, 200, 300, 600 KB
 * va cac tien trinh 212, 417, 112, 426 KB.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "allocation_algorithms.h"
#include "memory_manager.h"

typedef MemoryResult (*AllocFn)(MemoryManager *, const char *, size_t);

static const size_t BLOCKS[5] = {100U, 500U, 200U, 300U, 600U};
/* Dia chi bat dau cua B1..B5. */
static const size_t B1 = 0U, B2 = 100U, B3 = 600U, B4 = 800U, B5 = 1100U;
#define FAIL_ADDR ((size_t)-1)

static void init_classic(MemoryManager *m)
{
    assert(memory_manager_init_from_blocks(m, BLOCKS, 5U) == MEMORY_OK);
    assert(memory_manager_validate(m));
}

static size_t block_count(const MemoryManager *m)
{
    const MemoryBlock *b;
    size_t n = 0U;
    for (b = m->head; b != NULL; b = b->next) {
        n++;
    }
    return n;
}

static size_t start_of(const MemoryManager *m, const char *id)
{
    const MemoryBlock *b = memory_manager_find_process_block(m, id);
    assert(b != NULL);
    return b->start_address;
}

/* Cap P1..P4 va kiem tra tung tien trinh nam o dau (FAIL_ADDR = khong cap duoc). */
static void run_classic(AllocFn alloc, const size_t expected[4],
                        size_t expected_internal, size_t expected_ok)
{
    static const size_t SIZES[4] = {212U, 417U, 112U, 426U};
    static const char *const IDS[4] = {"P1", "P2", "P3", "P4"};
    MemoryManager m;
    size_t i;
    size_t ok = 0U;

    init_classic(&m);
    for (i = 0U; i < 4U; i++) {
        MemoryResult r = alloc(&m, IDS[i], SIZES[i]);
        if (expected[i] == FAIL_ADDR) {
            assert(r == MEMORY_NO_SUITABLE_BLOCK);
            assert(memory_manager_find_process(&m, IDS[i]) == NULL);
        } else {
            assert(r == MEMORY_OK);
            assert(start_of(&m, IDS[i]) == expected[i]);
            ok++;
        }
        assert(memory_manager_validate(&m));
    }
    assert(ok == expected_ok);
    assert(m.statistics.successful_allocations == expected_ok);
    assert(m.statistics.failed_allocations == 4U - expected_ok);
    assert(m.statistics.internal_fragmentation_bytes == expected_internal);
    assert(m.statistics.split_operations == 0U);
    assert(block_count(&m) == 5U);        /* khong bao gio tach khoi */
    assert(m.total_memory == 1700U);
    assert(!m.allow_split);
    memory_manager_destroy(&m);
}

static void test_classic_example_four_algorithms(void)
{
    const size_t first[4] = {B2, B5, B3, FAIL_ADDR};
    const size_t next[4] = {B2, B5, B3, FAIL_ADDR};
    const size_t best[4] = {B4, B2, B3, B5};
    const size_t worst[4] = {B5, B2, B4, FAIL_ADDR};

    run_classic(memory_manager_allocate_first_fit, first, 559U, 3U);
    run_classic(memory_manager_allocate_next_fit, next, 559U, 3U);
    run_classic(memory_manager_allocate_best_fit, best, 433U, 4U);
    run_classic(memory_manager_allocate_worst_fit, worst, 659U, 3U);
}

static void test_init_from_blocks(void)
{
    MemoryManager m;
    MemoryManager untouched = {0};
    const size_t zero_in_middle[3] = {100U, 0U, 50U};
    const size_t overflow[2] = {(size_t)-1, 1U};
    const size_t one[1] = {777U};
    const MemoryBlock *b;
    size_t expected_start = 0U;
    size_t i = 0U;

    m = untouched;
    /* Doi so sai: bao loi, manager khong bi thay doi. */
    assert(memory_manager_init_from_blocks(NULL, BLOCKS, 5U) ==
           MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_init_from_blocks(&m, NULL, 5U) ==
           MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_init_from_blocks(&m, BLOCKS, 0U) == MEMORY_INVALID_SIZE);
    assert(memory_manager_init_from_blocks(&m, zero_in_middle, 3U) ==
           MEMORY_INVALID_SIZE);
    assert(memory_manager_init_from_blocks(&m, overflow, 2U) ==
           MEMORY_INVALID_SIZE);
    assert(m.head == NULL && m.total_memory == 0U && !m.allow_split);

    /* Thanh cong: cac khoi noi tiep, tong dung. */
    init_classic(&m);
    for (b = m.head; b != NULL; b = b->next, i++) {
        assert(b->start_address == expected_start);
        assert(b->size == BLOCKS[i]);
        assert(b->status == BLOCK_FREE);
        expected_start += BLOCKS[i];
    }
    assert(i == 5U && expected_start == m.total_memory);
    assert(memory_manager_free_bytes(&m) == 1700U);
    memory_manager_destroy(&m);

    /* Chi co mot khoi. */
    assert(memory_manager_init_from_blocks(&m, one, 1U) == MEMORY_OK);
    assert(block_count(&m) == 1U && m.total_memory == 777U);
    assert(memory_manager_allocate_first_fit(&m, "A", 1U) == MEMORY_OK);
    assert(m.head->size == 777U); /* cap 1 KB nhung chiem ca khoi */
    assert(m.statistics.internal_fragmentation_bytes == 776U);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Che do dong van la mac dinh. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(m.allow_split);
    assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK);
    assert(m.statistics.internal_fragmentation_bytes == 0U);
    memory_manager_destroy(&m);
}

/* Khong gop khoi khi giai phong, va phan thua tra ve dung. */
static void test_free_never_merges_blocks(void)
{
    MemoryManager m;
    init_classic(&m);
    assert(memory_manager_allocate_best_fit(&m, "P1", 212U) == MEMORY_OK); /* B4 */
    assert(memory_manager_allocate_best_fit(&m, "P2", 417U) == MEMORY_OK); /* B2 */
    assert(memory_manager_allocate_best_fit(&m, "P3", 112U) == MEMORY_OK); /* B3 */
    assert(memory_manager_allocate_best_fit(&m, "P4", 426U) == MEMORY_OK); /* B5 */
    assert(m.statistics.internal_fragmentation_bytes == 433U);

    /* Giai phong P1 (B4, 300) va P3 (B3, 200): hai khoi trong nam sat nhau. */
    assert(memory_manager_deallocate(&m, "P1") == MEMORY_OK);
    assert(m.statistics.internal_fragmentation_bytes == 433U - 88U);
    assert(memory_manager_deallocate(&m, "P3") == MEMORY_OK);
    assert(m.statistics.internal_fragmentation_bytes == 433U - 88U - 88U);
    assert(block_count(&m) == 5U);                     /* khong gop */
    assert(m.statistics.coalescing_operations == 0U);
    assert(memory_manager_coalesce_free_blocks(&m) == 0U);
    assert(memory_manager_validate(&m));               /* hop le du 2 khoi trong ke nhau */

    /* 200 + 300 = 500 lien ke nhau nhung yeu cau 450 van that bai. */
    assert(memory_manager_free_bytes(&m) == 100U + 200U + 300U);
    assert(memory_manager_allocate_first_fit(&m, "BIG", 450U) ==
           MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_find_process(&m, "BIG") == NULL);

    /* Cap lai vao dung khoi vua giai phong. */
    assert(memory_manager_allocate_best_fit(&m, "R", 150U) == MEMORY_OK);
    assert(start_of(&m, "R") == B3);                   /* khoi 200 vua vac nhat */
    assert(m.statistics.internal_fragmentation_bytes == 433U - 88U - 88U + 50U);

    /* Giai phong het: phan thua ve 0, van 5 khoi. */
    assert(memory_manager_deallocate(&m, "R") == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "P2") == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "P4") == MEMORY_OK);
    assert(m.statistics.internal_fragmentation_bytes == 0U);
    assert(memory_manager_used_bytes(&m) == 0U);
    assert(block_count(&m) == 5U);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

/* Next Fit tiep tuc ngay sau khoi vua cap (khoi ke tiep, khong phai trong khoi cu). */
static void test_next_fit_position_in_fixed_mode(void)
{
    MemoryManager m;
    init_classic(&m);
    assert(memory_manager_allocate_next_fit(&m, "P1", 212U) == MEMORY_OK); /* B2 */
    assert(m.next_search_address == B3); /* dau khoi B3 = cuoi khoi B2 */
    assert(memory_manager_allocate_next_fit(&m, "P2", 417U) == MEMORY_OK); /* B5 */
    assert(m.next_search_address == 1700U);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

/* reserve trong che do co dinh: chi nhan vung tron khoi. */
static void test_reserve_whole_blocks_only(void)
{
    MemoryManager m;
    init_classic(&m);

    assert(memory_manager_reserve_range(&m, 0U, 50U) == MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_reserve_range(&m, 50U, 100U) == MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_reserve_range(&m, 100U, 499U) == MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_reserve_range(&m, 0U, 101U) == MEMORY_INVALID_ARGUMENT);
    assert(block_count(&m) == 5U && memory_manager_reserved_bytes(&m) == 0U);

    assert(memory_manager_reserve_range(&m, B1, 100U) == MEMORY_OK); /* dung khoi B1 */
    assert(memory_manager_reserve_range(&m, B2, 500U + 200U) == MEMORY_OK); /* B2+B3 */
    assert(block_count(&m) == 5U);
    assert(memory_manager_reserved_bytes(&m) == 800U);
    assert(memory_manager_validate(&m));

    /* Khong chong len vung da reserve, khong cap phat vao do. */
    assert(memory_manager_reserve_range(&m, B1, 100U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_allocate_worst_fit(&m, "A", 50U) == MEMORY_OK);
    assert(start_of(&m, "A") == B5); /* chi con B4 (300) va B5 (600): lon nhat la B5 */
    assert(memory_manager_reserve_range(&m, B5, 600U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

static void test_clone_keeps_mode_and_statistics(void)
{
    MemoryManager m, c;
    init_classic(&m);
    assert(memory_manager_allocate_first_fit(&m, "P1", 212U) == MEMORY_OK);
    assert(memory_manager_clone(&m, &c) == MEMORY_OK);
    assert(!c.allow_split);
    assert(c.statistics.internal_fragmentation_bytes == 288U);
    assert(memory_manager_validate(&c));

    /* Ban sao doc lap voi ban goc. */
    assert(memory_manager_allocate_best_fit(&c, "P2", 417U) == MEMORY_OK);
    assert(memory_manager_find_process(&m, "P2") == NULL);
    assert(m.statistics.internal_fragmentation_bytes == 288U);
    assert(c.statistics.internal_fragmentation_bytes == 288U + 183U);
    assert(block_count(&c) == 5U && block_count(&m) == 5U);
    memory_manager_destroy(&c);
    memory_manager_destroy(&m);

    /* Ban sao cua che do dong van la che do dong. */
    assert(memory_manager_init(&m, 500U) == MEMORY_OK);
    assert(memory_manager_clone(&m, &c) == MEMORY_OK);
    assert(c.allow_split);
    memory_manager_destroy(&c);
    memory_manager_destroy(&m);
}

/* validate phai bat duoc so lieu phan manh trong bi lech, va hieu quy tac cua tung che do. */
static void test_validate_in_both_modes(void)
{
    MemoryManager m;

    init_classic(&m);
    assert(memory_manager_allocate_first_fit(&m, "P1", 212U) == MEMORY_OK);
    assert(memory_manager_validate(&m));
    m.statistics.internal_fragmentation_bytes += 1U;
    assert(!memory_manager_validate(&m));
    m.statistics.internal_fragmentation_bytes -= 1U;
    m.process_head->requested_size = 300U; /* lon hon kich thuoc khoi cap */
    assert(!memory_manager_validate(&m));
    m.process_head->requested_size = 212U;
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Che do dong: tien trinh phai dung dung kich thuoc yeu cau. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK);
    m.process_head->requested_size = 60U;
    m.statistics.internal_fragmentation_bytes = 40U;
    assert(!memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

/* Moi buoc cua mot chuoi thao tac ngau nhien deu hop le (ca 4 thuat toan). */
static unsigned long long rng_state;

static unsigned next_rand(void)
{
    rng_state = rng_state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(rng_state >> 33);
}

static void test_random_workload_fixed_mode(void)
{
    static const size_t SIZES[8] = {100U, 500U, 200U, 300U, 600U, 50U, 250U, 400U};
    static const size_t STARTS[8] = {0U, 100U, 600U, 800U, 1100U, 1700U, 1750U, 2000U};
    AllocFn fns[4] = {memory_manager_allocate_first_fit,
                      memory_manager_allocate_next_fit,
                      memory_manager_allocate_best_fit,
                      memory_manager_allocate_worst_fit};
    size_t a;

    for (a = 0U; a < 4U; a++) {
        MemoryManager m;
        unsigned counter = 0U;
        unsigned op;
        rng_state = 4242ULL + (unsigned long long)a * 17ULL;
        assert(memory_manager_init_from_blocks(&m, SIZES, 8U) == MEMORY_OK);
        for (op = 0U; op < 2500U; op++) {
            char id[32];
            unsigned r = next_rand() % 100U;
            if (r < 50U) {
                (void)snprintf(id, sizeof id, "P%u", counter++);
                (void)fns[a](&m, id, (size_t)(next_rand() % 650U));
            } else if (r < 88U) {
                (void)snprintf(id, sizeof id, "P%u", next_rand() % (counter + 2U));
                (void)memory_manager_deallocate(&m, id);
            } else if (r < 94U) {
                unsigned k = next_rand() % 8U;
                (void)memory_manager_reserve_range(&m, STARTS[k], SIZES[k]);
            } else {
                (void)memory_manager_reserve_range(&m, (size_t)(next_rand() % 2500U),
                                                   (size_t)(next_rand() % 300U));
            }
            assert(memory_manager_validate(&m));
            assert(block_count(&m) == 8U);
            assert(m.statistics.split_operations == 0U);
            assert(m.statistics.allocation_requests ==
                   m.statistics.successful_allocations +
                   m.statistics.failed_allocations);
        }
        memory_manager_destroy(&m);
    }
}

/*
 * reset phai giu dung so do khoi o che do co dinh, va chi tao 1 khoi o che do
 * dong. Moi thao tac khac (cap phat, giai phong, danh rieng) bi xoa.
 */
static void test_reset_keeps_fixed_layout(void)
{
    MemoryManager m;
    const MemoryBlock *b;
    size_t i;
    size_t expected_start = 0U;

    init_classic(&m);
    assert(memory_manager_allocate_first_fit(&m, "P1", 212U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "P2", 50U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&m, B3, BLOCKS[2]) == MEMORY_OK);
    assert(memory_manager_reset(&m) == MEMORY_OK);
    assert(!m.allow_split);
    assert(m.total_memory == 1700U);
    assert(block_count(&m) == 5U);
    assert(m.process_head == NULL);
    assert(m.statistics.successful_allocations == 0U);
    assert(m.statistics.successful_deallocations == 0U);
    assert(m.statistics.internal_fragmentation_bytes == 0U);
    assert(!m.next_search_initialized);
    for (b = m.head, i = 0U; b != NULL; b = b->next, i++) {
        assert(b->size == BLOCKS[i]);
        assert(b->status == BLOCK_FREE);
        assert(b->start_address == expected_start);
        expected_start += BLOCKS[i];
    }
    assert(i == 5U);
    assert(memory_manager_validate(&m));
    /* Sau reset van cap phat duoc nhu bai kinh dien. */
    assert(memory_manager_allocate_first_fit(&m, "P1", 212U) == MEMORY_OK);
    assert(start_of(&m, "P1") == B2);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Che do dong: reset quay ve 1 khoi TRONG bang tong bo nho. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK);
    assert(memory_manager_reset(&m) == MEMORY_OK);
    assert(m.allow_split);
    assert(block_count(&m) == 1U);
    assert(m.head->start_address == 0U);
    assert(m.head->size == 1000U);
    assert(m.head->status == BLOCK_FREE);
    assert(m.process_head == NULL);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

int main(void)
{
    test_classic_example_four_algorithms();
    test_init_from_blocks();
    test_free_never_merges_blocks();
    test_next_fit_position_in_fixed_mode();
    test_reserve_whole_blocks_only();
    test_clone_keeps_mode_and_statistics();
    test_validate_in_both_modes();
    test_reset_keeps_fixed_layout();
    test_random_workload_fixed_mode();
    puts("Fixed-partition tests passed.");
    return 0;
}
