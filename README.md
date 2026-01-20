# Demand Paging

## Overview
Implementation of demand paging with virtual memory support for the Xinu operating system. This project implements multi-level page tables, page fault handling, backing store management, and the Second-Chance page replacement policy.

## Key Features
- **Virtual Memory Management**: Multi-level paging (page directories and page tables) with support for 4KB pages
- **Demand Paging**: Pages loaded from backing stores only when accessed (page fault mechanism)
- **Virtual Heap**: Private heap for processes created with `vcreate()` backed by virtual memory
- **Backing Store Management**: 8 backing stores (256 pages each) emulating disk space
- **Page Replacement**: Second-Chance (SC) algorithm for frame eviction
- **System Calls**: `xmmap()`, `xmunmap()`, `vcreate()`, `vgetmem()`, `vfreemem()`
- **Page Fault Handler**: Interrupt 14 (ISR) to handle page faults and load pages on demand
- **Inverted Page Table**: Efficient frame-to-page mapping for tracking physical memory

## Files Modified/Created

### Created Files
- [`paging/bs_func.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/bs_func.c) - Backing store utility functions
- [`paging/get_bs.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/get_bs.c) - Backing store allocation
- [`paging/release_bs.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/release_bs.c) - Backing store deallocation
- [`paging/page.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/page.c) - Page directory and page table operations
- [`paging/policy.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/policy.c) - Second-Chance page replacement policy

### Modified Files
- [`paging/xm.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/xm.c) - Implemented `xmmap()` and `xmunmap()` syscalls
- [`paging/vcreate.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/vcreate.c) - Implemented virtual process creation
- [`paging/vgetmem.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/vgetmem.c) - Virtual heap memory allocation
- [`paging/vfreemem.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/vfreemem.c) - Virtual heap memory deallocation
- [`paging/pfint.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/pfint.c) - Page fault interrupt handler
- [`paging/frame.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/frame.c) - Frame table (inverted page table) management
- [`paging/bsm.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/bsm.c) - Backing store map management
- [`paging/read_bs.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/read_bs.c) - Read pages from backing store
- [`paging/write_bs.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/write_bs.c) - Write pages to backing store
- [`paging/pr_debug.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/paging/pr_debug.c) - Page replacement debug logging
- [`sys/initialize.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/sys/initialize.c) - System initialization with paging enabled
- [`sys/i386.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/sys/i386.c) - x86 memory setup and paging enablement
- [`sys/create.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/sys/create.c) - Process creation updates
- [`sys/kill.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/sys/kill.c) - Process cleanup including paging structures
- [`sys/resched.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/sys/resched.c) - Context switch with PDBR register update
- [`sys/main.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/sys/main.c) - Test harness
- [`h/paging.h`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/h/paging.h) - Paging data structures
- [`h/mem.h`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/h/mem.h) - Memory constants
- [`compile/Makefile`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/compile/Makefile) - Added paging source files

## How to Build and Run

### Build
```bash
cd compile
make
```

### Run
The system boots into Xinu and automatically runs the test cases defined in [`main.c`](https://github.com/devangsaraogi/xinu-virtual-memory/blob/main/sys/main.c). Tests verify:
- Shared memory via `xmmap()`
- Virtual heap allocation via `vgetmem()` and `vfreemem()`
- Page fault handling and backing store operations
- Page replacement policy

### Clean
```bash
cd compile
make clean
```

## Memory Layout (16 MB Total)

```
Pages 4096+      : Virtual Memory (processes)
Pages 2048-4095  : 8 Backing Stores (256 pages each)
Pages 1024-2047  : Physical Frames (page tables, directories, data)
Pages 406-1023   : Physical Heap (getmem/freemem)
Pages 160-405    : Hole (reserved)
Pages 25-159     : Kernel Memory
Pages 0-24       : Xinu Executable
```

## Expected Results

### Test 1: Shared Memory (`xmmap`)
```
1: shared memory
0x40000000: A
0x40001000: B
...
0x40019000: Z
```

### Test 2: Virtual Heap (`vgetmem`/`vfreemem`)
```
2: vgetmem/vfreemem
pid 47 has private heap
ready to allocate heap space
heap allocated at 1000000
heap variable: 100 200
```

## Notes/Assumptions
- Maximum 8 virtual processes active at once (one per backing store)
- Virtual heap resides in pages 4096-4351
- Global page tables map first 16MB of physical memory
- Page tables allocated/deallocated dynamically on demand
- Page directories pre-allocated on process creation
- NULL process has no private heap
- `NFRAMES` constant (default 1024) controls available frame pool
- Second-Chance algorithm uses accessed bit (`pt_acc`) for replacement decisions
- TLB invalidation handled automatically on CR3 updates (context switch)
- Dirty pages written back to backing store before eviction
- Test programs should not be in `main.c` as it will be replaced during grading
- Debug output must be disabled before submission

## Page Replacement Debug Mode
Enable with `enable_pr_debug()` to print replaced frame numbers during eviction:
```c
enable_pr_debug();  // Turn on debug output
// ... run tests ...
disable_pr_debug(); // Turn off debug output
```

## Acknowledgments

This project was completed as part of the graduate-level Operating Systems course (Fall 2025), **CSC 501: Operating Systems Principles**, at North Carolina State University, instructed by **Prof. Man-Ki Yoon**.

## Additional Resources
- See [ASSIGNMENT.md](ASSIGNMENT.md) for complete project specification
- Intel System Programming Guide (Volume 3)
- Address Translation examples for Intel Processors
