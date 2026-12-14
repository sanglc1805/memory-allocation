# Test report

The built-in tests cover:

- Splitting a free block.
- Releasing processes.
- Coalescing adjacent free blocks.
- Deep-copy independence.
- Successful and failed allocation requests.
- Manager invariant validation.
- Next Fit cursor isolation when other algorithms allocate.
- Rejection of unknown simulator operation types.
- Start-address reporting in the memory map and process table.

Run them with:

```sh
make test
```
