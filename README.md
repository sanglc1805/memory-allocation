# Memory Allocation Simulator

C11/Linux simulator for contiguous variable-partition memory allocation.

Implemented algorithms:

- First Fit
- Next Fit
- Best Fit
- Worst Fit

## Build

```sh
make
```

## Run

```sh
make run
```

The comparison menu clones the current memory state and replays the same
operation sequence independently for all four algorithms. For each algorithm it
prints statistics and the final process table, including each process's start
address, so placement differences are visible.

The menu also runs all four algorithms on one process list (`9. Chạy 4 thuật
toán trên danh sách tiến trình`). It asks for the number of fixed blocks (`0`
means variable partitions), then the total memory (variable mode) or the size of
each block (fixed mode), then the processes. It prints a table of start addresses
(or `FAIL`) and the statistics of each algorithm. This uses the batch API in
`include/batch.h` and `src/batch.c`, which has no dependency on the menu.

In variable-partition mode all four columns are equal, because only one free
block exists at any time. Use fixed blocks to see different placements. Example:
blocks `100 500 200 300 600`, processes `212 417 112 426`.

The menu also supports reserving a range of free memory. Reserved blocks are
shown as `RESERVED` and are never selected by allocation algorithms.

Next Fit keeps its own search cursor. Only a successful Next Fit allocation
advances the cursor; First Fit, Best Fit, and Worst Fit do not move it.

`examples/comparison-workload.txt` is a sample allocation/free sequence that can
be entered in the comparison menu.

Additional CLI operations:

- `Display active processes` shows the current process list.
- `Reset memory` requires typing `RESET`. It restores the initial layout
  (one FREE block for variable partitions, the same blocks for fixed
  partitions) and clears processes, statistics, and the Next Fit cursor.

The memory map uses an ASCII box layout with ANSI colors when running in a
terminal. Set `COLUMNS` to emulate a narrow terminal and force multiple block
rows, for example:

```sh
COLUMNS=60 ./memory_simulator
```
