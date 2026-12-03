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
operation sequence independently for all four algorithms.

The menu also supports reserving a range of free memory. Reserved blocks are
shown as `RESERVED` and are never selected by allocation algorithms.

The memory map uses an ASCII box layout. Set `COLUMNS` to emulate a narrow
terminal and force multiple block rows, for example:

```sh
COLUMNS=60 ./memory_simulator
```
