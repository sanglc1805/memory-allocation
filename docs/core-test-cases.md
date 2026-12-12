# Core Memory Manager - Test cases (Nguoi 2)

Chay tat ca: `sh tests/run_all_tests.sh` (hoac `gmake test` cho 2 test cu).
Moi test in 1 dong "... passed." va khong co `Assertion failed`.

| File | Noi dung chinh |
|---|---|
| `test_memory_manager.c` | Cap phat, giai phong, gop khoi, reserve co ban |
| `test_comprehensive.c` | Kich ban tong hop cua nhom |
| `test_core_stats.c` | Thong ke dung (kich ban 5/4/1/12), yeu cau sai dem 1 lan, that bai khong doi bo nho |
| `test_allocation_common.c` | 4 thuat toan tren cung 1 bo cuc, so khoi duoc xem (`inspected_blocks`), selector tu viet, ham chung `allocate_with` |
| `test_core_edge_cases.c` | ID dai >31 ky tu, 2 ID trung 31 ky tu dau, reserve sai/tach khoi, khoi la, `validate` bat du lieu hong, Next Fit sau khi gop, workload ngau nhien (validate moi buoc) |
| `test_fixed_partition.c` | Phan vung co dinh (xem duoi) |

## Bai kinh dien (phan vung co dinh)

Cac khoi B1..B5 = 100, 500, 200, 300, 600 (bat dau 0, 100, 600, 800, 1100). Tien trinh P1..P4 = 212, 417, 112, 426.

| Thuat toan | P1 | P2 | P3 | P4 | Phan manh trong | OK / Fail |
|---|---|---|---|---|---|---|
| First Fit | B2 | B5 | B3 | that bai | 559 | 3 / 1 |
| Next Fit | B2 | B5 | B3 | that bai | 559 | 3 / 1 |
| Best Fit | B4 | B2 | B3 | B5 | 433 | 4 / 0 |
| Worst Fit | B5 | B2 | B4 | that bai | 659 | 3 / 1 |

## Cac truong hop khac cua `test_fixed_partition.c`

- `init_from_blocks`: doi so NULL, so luong 0, kich thuoc 0, tran so -> loi va manager khong doi; 1 khoi duy nhat; che do dong van la mac dinh.
- Giai phong khong gop: sau khi giai phong 2 khoi ke nhau van la 5 khoi, yeu cau 450 that bai (`MEMORY_NO_SUITABLE_BLOCK`); phan manh trong tru dung.
- Next Fit: con tro tim kiem di den dau khoi ke tiep.
- `reserve_range`: chi nhan vung tron khoi; 4 kieu sai ranh gioi bi tu choi.
- `clone` giu che do va thong ke, ban sao doc lap.
- `validate` bat phan manh trong bi lech va `requested_size` lon hon khoi.
- Workload ngau nhien 4 thuat toan x 2500 thao tac: moi buoc `validate` dung, luon 8 khoi, `split_operations == 0`.

## Kiem tra them (chay ngoai, khong nam trong repo)

ASan/UBSan sach; mo phong `malloc` that bai khi khoi tao va cap phat: bo nho khong bi hong, khong ro ri; che do dong cho ket qua giong het truoc GD4 (6000 thao tac x 4 thuat toan).
