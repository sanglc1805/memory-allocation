# Design overview

The simulator models a contiguous variable-partition memory as an ordered
linked list of `MemoryBlock` nodes. Each node is either FREE or USED by one
process. Allocation algorithms only select a suitable free node; the common
memory manager performs splitting, process registration, and statistics
updates.

`MemoryManager` stores the block list, active process list, statistics, and a
Next Fit search address. Next Fit stores an address rather than a raw node
pointer, so coalescing cannot leave a dangling search cursor. Only successful
Next Fit allocations advance this cursor; the other algorithms leave it
untouched, so switching algorithms does not silently change Next Fit's starting
point.

Comparison creates a deep clone of the initial manager for each algorithm and
replays the same operation sequence on every clone.
