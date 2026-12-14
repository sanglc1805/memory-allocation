# Core Memory Manager - API (Nguoi 2)

File: `include/memory_manager.h`, `include/allocation_algorithms.h`, `include/statistics.h`.

## 1. Hai che do

| | Phan vung dong (mac dinh) | Phan vung co dinh |
|---|---|---|
| Tao | `memory_manager_init(&m, total)` | `memory_manager_init_from_blocks(&m, sizes, count)` |
| `m.allow_split` | `true` | `false` |
| Cap phat | Tach khoi, phan du thanh khoi FREE | Chiem tron khoi, khong tach |
| Giai phong | Gop cac khoi FREE ke nhau | Khong gop; khoi giu nguyen kich thuoc |
| Phan manh trong | luon 0 | `statistics.internal_fragmentation_bytes` |
| `reserve_range` | Tach khoi neu can | Chi nhan vung trung dung ranh gioi khoi, sai -> `MEMORY_INVALID_ARGUMENT` |

`memory_manager_clone` giu nguyen che do. Batch co 2 ham: `batch_run_all` (dong) va `batch_run_all_from_blocks` (co dinh).

## 2. Ma ket qua `MemoryResult`

| Ma | Y nghia |
|---|---|
| `MEMORY_OK` | Thanh cong |
| `MEMORY_INVALID_ARGUMENT` | Con tro NULL, ID rong hoac dai hon 31 ky tu, reserve sai ranh gioi... |
| `MEMORY_INVALID_SIZE` | Kich thuoc 0, tran so, danh sach khoi rong |
| `MEMORY_DUPLICATE_PROCESS` | ID da ton tai |
| `MEMORY_PROCESS_NOT_FOUND` | ID khong co trong bo nho |
| `MEMORY_NO_SUITABLE_BLOCK` | Khong co khoi FREE du lon |
| `MEMORY_ALLOCATION_FAILED` | `malloc` that bai (bo nho khong bi thay doi) |
| `MEMORY_INCONSISTENT_STATE` | Cau truc du lieu bi hong |

Quy tac chung: **thao tac that bai khong lam thay doi bo nho**, va thong ke dem dung 1 lan.

## 3. Ham

Khoi tao va huy:
- `MemoryResult memory_manager_init(MemoryManager *, size_t total_memory)`
- `MemoryResult memory_manager_init_from_blocks(MemoryManager *, const size_t *block_sizes, size_t block_count)`: loi thi manager khong doi.
- `void memory_manager_destroy(MemoryManager *)`
- `MemoryResult memory_manager_clone(const MemoryManager *source, MemoryManager *clone)`

Cap phat (4 thuat toan, cung chu ky):
- `memory_manager_allocate_first_fit / _next_fit / _best_fit / _worst_fit(MemoryManager *, const char *process_id, size_t requested_size)`
- Moi ham chi la loi goi `memory_manager_allocate_with(manager, selector, id, size)`. Muon them thuat toan moi chi can viet 1 ham `BlockSelector` (chon khoi, khong sua bo nho).

Giai phong, vung de danh:
- `MemoryResult memory_manager_deallocate(MemoryManager *, const char *process_id)`
- `MemoryResult memory_manager_reserve_range(MemoryManager *, size_t start_address, size_t size)`
- `size_t memory_manager_coalesce_free_blocks(MemoryManager *)`: tra ve so lan gop (luon 0 o che do co dinh).

Tra cuu: `memory_manager_find_process`, `memory_manager_find_process_block`, `memory_manager_validate_allocation_request`.

Do luong: `used_bytes`, `free_bytes`, `reserved_bytes`, `largest_free_block`, `free_block_count`, `used_block_count`, `reserved_block_count`.

Kiem tra tinh toan ven: `bool memory_manager_validate(const MemoryManager *)` (dung de assert trong test; kiem tra danh sach khoi, tien trinh, thong ke).

## 4. Thong ke (`manager->statistics`)

`allocation_requests`, `successful_allocations`, `failed_allocations` (luon: requests = success + failed), `deallocation_requests`, `successful_deallocations`, `split_operations`, `coalescing_operations`, `inspected_blocks`, `total_allocated_bytes`, **`internal_fragmentation_bytes`** (moi).

## 5. Viec can lam o phan cua Nguoi 1 / Nguoi 3

- Nguoi 3 (`display.c`): in them `manager->statistics.internal_fragmentation_bytes` va ten che do (`manager->allow_split ? "Dong" : "Co dinh"`). Menu cho nhap danh sach khoi roi goi `memory_manager_init_from_blocks`.
- Nguoi 1 (`batch.c`): da co `batch_run_all` (che do dong) va `batch_run_all_from_blocks` (che do co dinh). `clone` da giu che do.
- Makefile: `gmake test` moi chay 2 test cu. Co the them `sh tests/run_all_tests.sh` vao muc `test`.
