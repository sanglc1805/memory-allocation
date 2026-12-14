# Comprehensive test cases

| ID | Input / setup | Expected result |
|---|---|---|
| TC-01 | Memory 1000; First Fit: A=100, B=300, C=100; free A and C; allocate D=80 | D starts at 0; the selected free block is split; manager remains valid |
| TC-02 | Same layout; Best Fit: allocate D=120 | D starts at 400, the smallest suitable block |
| TC-03 | Same layout; Worst Fit: allocate D=80 | D starts at 400, the largest suitable block |
| TC-04 | Next Fit: A=100, B=100; free A; allocate C=80 | Search continues from the saved address and C starts at 200 |
| TC-05 | Next Fit after freeing B and C | Adjacent free blocks are coalesced into one 1000-unit block; a 1000-unit request succeeds |
| TC-06 | Memory 500; allocate A/B/C/X=100; free A and C; request D=150 | Total free memory is 300, but largest contiguous block is 100; request fails |
| TC-07 | Same state; request E=100 | Exact-size free block is converted to USED without a remainder block |
| TC-08 | Clone manager; allocate B only on clone | Original has no B; clone has B; both managers validate successfully |
| TC-09 | Input `abc` or `0` for total memory | Program reports invalid total size and exits with failure |
| TC-10 | Menu input `x` | Program reports invalid menu choice and continues |
| TC-11 | Allocate 101 in memory 100 | Program reports no suitable contiguous block |
| TC-12 | Free process `MISSING` | Program reports process not found |
| TC-13 | First Fit A=100, B=100; free A; Next Fit C=50 | First Fit did not move the Next Fit cursor, so C starts at 0 |
| TC-14 | Next Fit A=100, B=100; free A; First Fit C=50; Next Fit D=40 | C starts at 0, but the saved Next Fit cursor still points to 200, so D starts at 200 |
| TC-15 | Apply an operation whose type is neither `OP_ALLOCATE` nor `OP_FREE` | Simulator returns `MEMORY_INVALID_ARGUMENT` and leaves memory unchanged |
| TC-16 | Display the memory map and active process table | Each block shows its start address; each process row shows its allocated start address |

The API cases are implemented in `tests/test_comprehensive.c`; CLI cases were
also executed through the built binary.
