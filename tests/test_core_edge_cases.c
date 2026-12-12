/*
 * GD3: cac truong hop bien cua core memory manager.
 * Giai phong, ID khong hop le, reserve, validate, Next Fit, block la.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "allocation_algorithms.h"
#include "memory_manager.h"

typedef MemoryResult (*AllocFn)(MemoryManager *, const char *, size_t);

/* ---------- ham ho tro: chup lai bo nho de so sanh truoc/sau ---------- */

#define MAX_SNAP 64U

typedef struct {
    size_t count;
    size_t start[MAX_SNAP];
    size_t size[MAX_SNAP];
    int status[MAX_SNAP];
    char id[MAX_SNAP][PROCESS_ID_MAX + 1U];
} Snapshot;

static void take_snapshot(const MemoryManager *m, Snapshot *s)
{
    const MemoryBlock *b;
    s->count = 0U;
    for (b = m->head; b != NULL; b = b->next) {
        assert(s->count < MAX_SNAP);
        s->start[s->count] = b->start_address;
        s->size[s->count] = b->size;
        s->status[s->count] = (int)b->status;
        strcpy(s->id[s->count], b->process_id);
        s->count++;
    }
}

static int same_snapshot(const Snapshot *a, const Snapshot *b)
{
    size_t i;
    if (a->count != b->count) {
        return 0;
    }
    for (i = 0U; i < a->count; i++) {
        if (a->start[i] != b->start[i] || a->size[i] != b->size[i] ||
            a->status[i] != b->status[i] || strcmp(a->id[i], b->id[i]) != 0) {
            return 0;
        }
    }
    return 1;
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

static void check_counts(const MemoryManager *m)
{
    assert(m->statistics.allocation_requests ==
           m->statistics.successful_allocations +
           m->statistics.failed_allocations);
    assert(memory_manager_validate(m));
}

static size_t start_of(const MemoryManager *m, const char *id)
{
    const MemoryBlock *b = memory_manager_find_process_block(m, id);
    assert(b != NULL);
    return b->start_address;
}

/* ---------- 3.1 giai phong ---------- */

static void test_free_edge_cases(void)
{
    MemoryManager m;
    Snapshot before, after;

    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "B", 200U) == MEMORY_OK);
    take_snapshot(&m, &before);

    /* Tien trinh khong ton tai: bao loi, bo nho va thong ke khong doi. */
    assert(memory_manager_deallocate(&m, "NOPE") == MEMORY_PROCESS_NOT_FOUND);
    assert(memory_manager_deallocate(&m, "a") == MEMORY_PROCESS_NOT_FOUND);
    take_snapshot(&m, &after);
    assert(same_snapshot(&before, &after));
    assert(m.statistics.successful_deallocations == 0U);
    assert(memory_manager_validate(&m));

    /* Doi so sai. */
    assert(memory_manager_deallocate(NULL, "A") == MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_deallocate(&m, NULL) == MEMORY_INVALID_ARGUMENT);
    assert(memory_manager_deallocate(&m, "") == MEMORY_INVALID_ARGUMENT);
    take_snapshot(&m, &after);
    assert(same_snapshot(&before, &after));

    /* Giai phong lan hai cung mot tien trinh phai loi. */
    assert(memory_manager_deallocate(&m, "A") == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "A") == MEMORY_PROCESS_NOT_FOUND);
    assert(m.statistics.successful_deallocations == 1U);
    assert(memory_manager_used_bytes(&m) == 200U);
    assert(memory_manager_validate(&m));

    /* Giai phong het thi bo nho tro ve mot block trong duy nhat. */
    assert(memory_manager_deallocate(&m, "B") == MEMORY_OK);
    assert(block_count(&m) == 1U);
    assert(m.head->status == BLOCK_FREE && m.head->size == 1000U);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

/* ---------- ID qua dai: truoc day cap duoc nhung khong giai phong duoc ---------- */

static void test_long_process_id_is_rejected(void)
{
    AllocFn fns[4] = {memory_manager_allocate_first_fit,
                      memory_manager_allocate_next_fit,
                      memory_manager_allocate_best_fit,
                      memory_manager_allocate_worst_fit};
    char id31[PROCESS_ID_MAX + 1U];
    char id32[PROCESS_ID_MAX + 2U];
    char id31b[PROCESS_ID_MAX + 2U];
    size_t i;

    memset(id31, 'A', PROCESS_ID_MAX);
    id31[PROCESS_ID_MAX] = '\0';
    memset(id32, 'A', PROCESS_ID_MAX + 1U);
    id32[PROCESS_ID_MAX + 1U] = '\0';
    memcpy(id31b, id31, PROCESS_ID_MAX);
    id31b[PROCESS_ID_MAX] = 'B'; /* 31 ky tu dau giong id31 */
    id31b[PROCESS_ID_MAX + 1U] = '\0';

    for (i = 0U; i < 4U; i++) {
        MemoryManager m;
        assert(memory_manager_init(&m, 1000U) == MEMORY_OK);

        /* Dung 31 ky tu: hop le, tim thay va giai phong duoc. */
        assert(fns[i](&m, id31, 100U) == MEMORY_OK);
        assert(memory_manager_find_process(&m, id31) != NULL);

        /* 32 ky tu va ID chi khac o ky tu cuoi cung: bi tu choi. */
        assert(fns[i](&m, id32, 100U) == MEMORY_INVALID_ARGUMENT);
        assert(fns[i](&m, id31b, 100U) == MEMORY_INVALID_ARGUMENT);
        assert(memory_manager_find_process(&m, id32) == NULL);
        assert(memory_manager_deallocate(&m, id32) == MEMORY_INVALID_ARGUMENT);
        assert(memory_manager_used_bytes(&m) == 100U);
        assert(m.statistics.allocation_requests == 3U);
        assert(m.statistics.successful_allocations == 1U);
        assert(m.statistics.failed_allocations == 2U);
        check_counts(&m);

        assert(memory_manager_deallocate(&m, id31) == MEMORY_OK);
        assert(memory_manager_used_bytes(&m) == 0U);
        check_counts(&m);
        memory_manager_destroy(&m);
    }
}

/* ---------- 3.2 reserve: vung sai bi tu choi, bo nho khong doi ---------- */

static void test_reserve_rejects_bad_ranges(void)
{
    MemoryManager m;
    Snapshot before, after;

    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK); /* 0-99    */
    assert(memory_manager_allocate_first_fit(&m, "B", 100U) == MEMORY_OK); /* 100-199 */
    assert(memory_manager_reserve_range(&m, 500U, 100U) == MEMORY_OK);     /* 500-599 */
    take_snapshot(&m, &before);

    /* Sai kich thuoc, ngoai bien, tran so. */
    assert(memory_manager_reserve_range(&m, 300U, 0U) == MEMORY_INVALID_SIZE);
    assert(memory_manager_reserve_range(&m, 1000U, 10U) == MEMORY_INVALID_SIZE);
    assert(memory_manager_reserve_range(&m, 2000U, 10U) == MEMORY_INVALID_SIZE);
    assert(memory_manager_reserve_range(&m, 950U, 100U) == MEMORY_INVALID_SIZE);
    assert(memory_manager_reserve_range(&m, 10U, (size_t)-1) == MEMORY_INVALID_SIZE);
    assert(memory_manager_reserve_range(&m, (size_t)-1, 10U) == MEMORY_INVALID_SIZE);
    assert(memory_manager_reserve_range(NULL, 300U, 10U) != MEMORY_OK);

    /* Chong lan voi vung USED. */
    assert(memory_manager_reserve_range(&m, 0U, 10U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_reserve_range(&m, 50U, 100U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_reserve_range(&m, 190U, 20U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_reserve_range(&m, 150U, 400U) == MEMORY_NO_SUITABLE_BLOCK);

    /* Chong lan voi vung RESERVED. */
    assert(memory_manager_reserve_range(&m, 500U, 100U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_reserve_range(&m, 550U, 10U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_reserve_range(&m, 450U, 100U) == MEMORY_NO_SUITABLE_BLOCK);
    assert(memory_manager_reserve_range(&m, 590U, 100U) == MEMORY_NO_SUITABLE_BLOCK);

    /* Moi lan that bai deu khong lam doi bo nho. */
    take_snapshot(&m, &after);
    assert(same_snapshot(&before, &after));
    assert(memory_manager_reserved_bytes(&m) == 100U);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

/* ---------- reserve thanh cong: tach block dung cho ---------- */

static void test_reserve_splits_blocks(void)
{
    MemoryManager m;

    /* Giua mot block trong: FREE | RESERVED | FREE */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&m, 300U, 100U) == MEMORY_OK);
    assert(block_count(&m) == 3U);
    assert(m.head->status == BLOCK_FREE && m.head->size == 300U);
    assert(m.head->next->status == BLOCK_RESERVED);
    assert(m.head->next->start_address == 300U && m.head->next->size == 100U);
    assert(m.head->next->next->status == BLOCK_FREE);
    assert(m.head->next->next->start_address == 400U);
    assert(m.head->next->next->size == 600U);
    assert(memory_manager_reserved_bytes(&m) == 100U);
    assert(memory_manager_free_bytes(&m) == 900U);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Sat dau bo nho. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&m, 0U, 50U) == MEMORY_OK);
    assert(block_count(&m) == 2U && m.head->status == BLOCK_RESERVED);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Cham cuoi bo nho (start + size == total, khong tran). */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&m, 900U, 100U) == MEMORY_OK);
    assert(block_count(&m) == 2U && m.head->next->status == BLOCK_RESERVED);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Giu cho toan bo bo nho: khong con gi de cap phat. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&m, 0U, 1000U) == MEMORY_OK);
    assert(block_count(&m) == 1U && m.head->status == BLOCK_RESERVED);
    assert(memory_manager_allocate_first_fit(&m, "A", 1U) ==
           MEMORY_NO_SUITABLE_BLOCK);
    check_counts(&m);
    memory_manager_destroy(&m);

    /* Hai vung reserve sat nhau van hop le. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&m, 100U, 100U) == MEMORY_OK);
    assert(memory_manager_reserve_range(&m, 200U, 100U) == MEMORY_OK);
    assert(block_count(&m) == 4U);
    assert(memory_manager_reserved_bytes(&m) == 200U);
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

static void test_reserved_memory_is_never_allocated(void)
{
    AllocFn fns[4] = {memory_manager_allocate_first_fit,
                      memory_manager_allocate_next_fit,
                      memory_manager_allocate_best_fit,
                      memory_manager_allocate_worst_fit};
    size_t i;
    for (i = 0U; i < 4U; i++) {
        MemoryManager m;
        assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
        assert(memory_manager_reserve_range(&m, 0U, 500U) == MEMORY_OK);
        assert(fns[i](&m, "BIG", 600U) == MEMORY_NO_SUITABLE_BLOCK);
        assert(fns[i](&m, "OK", 500U) == MEMORY_OK);
        assert(start_of(&m, "OK") == 500U);
        check_counts(&m);
        memory_manager_destroy(&m);
    }

    /* Giai phong tien trinh canh vung RESERVED khong gop vao vung do. */
    {
        MemoryManager m;
        assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
        assert(memory_manager_allocate_first_fit(&m, "A", 100U) == MEMORY_OK);
        assert(memory_manager_reserve_range(&m, 100U, 100U) == MEMORY_OK);
        assert(memory_manager_deallocate(&m, "A") == MEMORY_OK);
        assert(block_count(&m) == 3U);
        assert(m.head->status == BLOCK_FREE && m.head->size == 100U);
        assert(m.head->next->status == BLOCK_RESERVED);
        assert(memory_manager_validate(&m));
        memory_manager_destroy(&m);
    }
}

/* ---------- 3.3 validate phai bat duoc trang thai hong ---------- */

static void make_two_processes(MemoryManager *m)
{
    assert(memory_manager_init(m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(m, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(m, "B", 200U) == MEMORY_OK);
    assert(memory_manager_validate(m));
}

static void test_validate_detects_corruption(void)
{
    MemoryManager m;
    MemoryBlock *tail;
    Process *first;

    /* Trang thai khong ton tai. */
    assert(!memory_manager_validate(NULL));
    {
        MemoryManager empty = {0};
        assert(!memory_manager_validate(&empty));
    }

    /* Block USED mat ma tien trinh. */
    make_two_processes(&m);
    m.head->process_id[0] = '\0';
    assert(!memory_manager_validate(&m));
    m.head->process_id[0] = 'A';
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Block USED khong co ban ghi Process. */
    make_two_processes(&m);
    first = m.process_head;
    m.process_head = first->next;
    assert(!memory_manager_validate(&m));
    first->next = m.process_head;
    m.process_head = first;
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Ban ghi Process sai kich thuoc hoac sai dia chi. */
    make_two_processes(&m);
    m.process_head->allocated_size = 7U;
    assert(!memory_manager_validate(&m));
    m.process_head->allocated_size = 100U;
    m.process_head->start_address = 5U;
    assert(!memory_manager_validate(&m));
    m.process_head->start_address = 0U;
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Hai ban ghi Process trung ten. */
    make_two_processes(&m);
    strcpy(m.process_head->next->process_id, "A");
    assert(!memory_manager_validate(&m));
    strcpy(m.process_head->next->process_id, "B");
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Block FREE lai co ma tien trinh. */
    make_two_processes(&m);
    tail = m.head->next->next;
    strcpy(tail->process_id, "X");
    assert(!memory_manager_validate(&m));
    tail->process_id[0] = '\0';
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Khoang trong giua hai block, hoac tong kich thuoc sai. */
    make_two_processes(&m);
    m.head->next->start_address += 1U;
    assert(!memory_manager_validate(&m));
    m.head->next->start_address -= 1U;
    tail = m.head->next->next;
    tail->size -= 1U;
    assert(!memory_manager_validate(&m));
    tail->size += 1U;
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Hai block FREE nam sat nhau (chua gop). Sua lai bang coalesce. */
    make_two_processes(&m);
    {
        MemoryBlock *b = m.head->next;
        Process *p = m.process_head->next;
        m.process_head->next = NULL;
        free(p);
        m.statistics.total_allocated_bytes -= b->size;
        b->status = BLOCK_FREE;
        b->process_id[0] = '\0';
        assert(!memory_manager_validate(&m));
        assert(memory_manager_coalesce_free_blocks(&m) == 1U);
        assert(memory_manager_validate(&m));
    }
    memory_manager_destroy(&m);

    /* Vi tri Next Fit nam ngoai bo nho. */
    make_two_processes(&m);
    m.next_search_initialized = true;
    m.next_search_address = m.total_memory + 1U;
    assert(!memory_manager_validate(&m));
    m.next_search_address = m.total_memory;
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);

    /* Thong ke total_allocated_bytes lech so voi bo nho thuc te. */
    make_two_processes(&m);
    m.statistics.total_allocated_bytes += 1U;
    assert(!memory_manager_validate(&m));
    m.statistics.total_allocated_bytes -= 1U;
    assert(memory_manager_validate(&m));
    memory_manager_destroy(&m);
}

/* ---------- 3.4 Next Fit sau khi giai phong va gop block ---------- */

static void test_next_fit_after_free_and_coalesce(void)
{
    MemoryManager m;

    /* Vi tri tim kiem ngay cuoi bo nho (== total): quay lai dau danh sach. */
    assert(memory_manager_init(&m, 300U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "B", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "C", 100U) == MEMORY_OK);
    assert(m.next_search_address == 300U);
    assert(memory_manager_deallocate(&m, "B") == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "D", 50U) == MEMORY_OK);
    assert(start_of(&m, "D") == 100U);
    check_counts(&m);
    memory_manager_destroy(&m);

    /* Vi tri tim kiem nam trong block vua bi gop. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "B", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "C", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "C") == MEMORY_OK); /* gop voi phan cuoi */
    assert(memory_manager_allocate_next_fit(&m, "D", 50U) == MEMORY_OK);
    assert(start_of(&m, "D") == 200U);
    check_counts(&m);
    memory_manager_destroy(&m);

    /* Giai phong tat ca roi cap lai. */
    assert(memory_manager_init(&m, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "A", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "B", 100U) == MEMORY_OK);
    assert(memory_manager_allocate_next_fit(&m, "C", 100U) == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "A") == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "B") == MEMORY_OK);
    assert(memory_manager_deallocate(&m, "C") == MEMORY_OK);
    assert(block_count(&m) == 1U);
    assert(memory_manager_allocate_next_fit(&m, "E", 400U) == MEMORY_OK);
    assert(start_of(&m, "E") == 0U);
    check_counts(&m);
    memory_manager_destroy(&m);
}

/* ---------- allocate_from_block chi nhan block cua chinh manager do ---------- */

static void test_allocate_from_block_rejects_wrong_blocks(void)
{
    MemoryManager original;
    MemoryManager clone;
    Snapshot o_before, o_after, c_before, c_after;

    assert(memory_manager_init(&original, 1000U) == MEMORY_OK);
    assert(memory_manager_allocate_first_fit(&original, "A", 100U) == MEMORY_OK);
    assert(memory_manager_clone(&original, &clone) == MEMORY_OK);
    take_snapshot(&original, &o_before);
    take_snapshot(&clone, &c_before);

    /* Block FREE cua manager khac (ban sao). */
    assert(memory_manager_allocate_from_block(&original, clone.head->next, "Z",
                                              100U) == MEMORY_INVALID_ARGUMENT);
    /* Block cua chinh no nhung dang USED. */
    assert(memory_manager_allocate_from_block(&original, original.head, "Z",
                                              10U) == MEMORY_NO_SUITABLE_BLOCK);
    /* Block FREE nhung qua nho. */
    assert(memory_manager_allocate_from_block(&original, original.head->next, "Z",
                                              5000U) == MEMORY_NO_SUITABLE_BLOCK);
    /* Block NULL. */
    assert(memory_manager_allocate_from_block(&original, NULL, "Z", 10U) ==
           MEMORY_INVALID_ARGUMENT);

    take_snapshot(&original, &o_after);
    take_snapshot(&clone, &c_after);
    assert(same_snapshot(&o_before, &o_after));
    assert(same_snapshot(&c_before, &c_after));
    assert(memory_manager_find_process(&original, "Z") == NULL);
    assert(original.statistics.failed_allocations == 4U);
    assert(memory_manager_validate(&original));
    assert(memory_manager_validate(&clone));
    memory_manager_destroy(&clone);
    memory_manager_destroy(&original);
}

/* ---------- 3.5 validate sau moi buoc split / coalesce / reserve ---------- */

static unsigned long long rng_state;

static unsigned next_rand(void)
{
    rng_state = rng_state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(rng_state >> 33);
}

static void test_random_workload_keeps_memory_valid(void)
{
    AllocFn fns[4] = {memory_manager_allocate_first_fit,
                      memory_manager_allocate_next_fit,
                      memory_manager_allocate_best_fit,
                      memory_manager_allocate_worst_fit};
    size_t a;
    for (a = 0U; a < 4U; a++) {
        MemoryManager m;
        unsigned counter = 0U;
        unsigned op;
        rng_state = 777ULL + (unsigned long long)a * 31ULL;
        assert(memory_manager_init(&m, 3000U) == MEMORY_OK);
        for (op = 0U; op < 2500U; op++) {
            char id[32];
            unsigned r = next_rand() % 100U;
            if (r < 50U) {
                unsigned dup = next_rand() % 100U;
                unsigned n = (dup < 4U && counter > 0U) ? next_rand() % counter
                                                        : counter++;
                (void)snprintf(id, sizeof id, "P%u", n);
                (void)fns[a](&m, id, (size_t)(next_rand() % 300U));
            } else if (r < 90U) {
                (void)snprintf(id, sizeof id, "P%u", next_rand() % (counter + 3U));
                (void)memory_manager_deallocate(&m, id);
            } else {
                (void)memory_manager_reserve_range(&m, (size_t)(next_rand() % 3100U),
                                                   (size_t)(next_rand() % 200U));
            }
            assert(memory_manager_validate(&m));
            assert(m.statistics.allocation_requests ==
                   m.statistics.successful_allocations +
                   m.statistics.failed_allocations);
        }
        memory_manager_destroy(&m);
    }
}

int main(void)
{
    test_free_edge_cases();
    test_long_process_id_is_rejected();
    test_reserve_rejects_bad_ranges();
    test_reserve_splits_blocks();
    test_reserved_memory_is_never_allocated();
    test_validate_detects_corruption();
    test_next_fit_after_free_and_coalesce();
    test_allocate_from_block_rejects_wrong_blocks();
    test_random_workload_keeps_memory_valid();
    puts("Core edge-case tests passed.");
    return 0;
}
