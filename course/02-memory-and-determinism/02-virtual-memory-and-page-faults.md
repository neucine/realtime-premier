# 2.2 Virtual memory and page faults

**Question:** The buffer is already allocated. Why does writing to it still enter the kernel?

The controller allocates a 64 MB sample history at startup. The allocation succeeds immediately. Six minutes later, a write to an address inside the buffer takes far longer than the surrounding writes. The pointer is valid, the memory is not swapped out, and no lock is held. The delay comes from the gap between reserving virtual address space and giving each page a physical frame.

## Virtual addresses are a promise, not a location

Your program uses **virtual addresses**. The memory management unit (MMU) translates each address into a physical address using page tables maintained by the kernel. The translation happens for every access, but a small cache called the **translation lookaside buffer (TLB)** holds recent translations so the common case is fast.

When you call `malloc` or `mmap`, the kernel usually reserves virtual address space without assigning physical memory to every page. It creates the mapping lazily. The first write to a page triggers a **page fault**: the CPU stops the instruction, enters the kernel, finds a physical frame, zeroes it for security, updates the page table, and returns. The instruction then retries. The program never sees the fault, but the time is spent inside the deadline.

A **minor page fault** maps a page that is already available in memory. A **major page fault** must read the page from storage, which is far slower. An **invalid fault** is a bug, such as a null or wild access, and normally terminates the process.

![A load missing the TLB, walking the page table, and taking a page fault before the hot loop can continue.](../../diagrams/page-fault-path.svg)

*Figure 1. A cache miss, a TLB miss, and a page fault are different events. A page fault changes the mapping; a TLB miss walks the page table; a cache miss fetches data. The costs depend on where the next level finds the object.*

## Three misses that are not the same

The words are often used interchangeably in conversation. Keep them separate:

| Event | What is missing? | What happens? |
| --- | --- | --- |
| Cache miss | The data line is not in this cache level | Fetch it from another cache or memory |
| TLB miss | The translation is not in the TLB | Walk the page table, then cache the translation |
| Page fault | The mapping is absent or invalid | Enter the kernel and change the page table |

A TLB miss can be cheap if the page-table entries are in cache. A page fault always enters the kernel and may allocate or read a page. A cache miss can be cheap if another core has the line. The measurement must name which event it observed. `perf stat` has separate counters for cache misses, TLB misses, and page faults; a trace can show the fault path.

## Pre-fault at startup

The fix for lazy allocation is to move the faults out of the hot path:

1. Allocate the full arena during initialization.
2. Touch every page, usually one byte per page, so the kernel maps it.
3. Lock the pages if the platform allows it, so they cannot be swapped out.
4. Verify that the expected number of pages is resident.
5. Never allocate from the general heap inside the real-time loop.

`mlockall(MCL_CURRENT | MCL_FUTURE)` asks Linux to lock current and future pages into physical memory. It does not pre-fault every page by itself, and it needs a sufficient `RLIMIT_MEMLOCK` or the right privilege. If the call fails, the program must say so rather than continue as if the pages were locked.

Pre-faulting does not eliminate the cost; it relocates it. Startup becomes slower and the process may use more resident memory. That is usually the right trade for a controller that runs for hours. For a short-lived process, the relocation may not be worth it.

## Huge pages and the TLB

A typical 4 KB page means a large working set needs many translations. If the TLB holds 64 entries, it covers only 256 KB of 4 KB pages. A scan over a 256 MB table can miss the TLB on almost every new page, forcing a page-table walk even when the data is in cache.

**Huge pages** reduce the number of translations. A 2 MB page covers 512 times as much memory as a 4 KB page; a 1 GB page covers far more. A small number of TLB entries can then cover a large arena. The trade-offs are real:

- allocation is less flexible and may require reserved pages;
- a partially used huge page wastes memory;
- the kernel's transparent huge page (THP) machinery can compact memory in the background and create unpredictable stalls;
- not every workload benefits; a small hot set already fits in the TLB.

For a latency-sensitive system, a common choice is to disable THP and reserve explicit huge pages at boot, then map them during startup. The exact configuration is platform-specific. Measure the TLB miss rate before and after; do not assume that bigger pages are always faster.

## The lab

The [page-fault lab](../../labs/04-page-faults/README.md) compares a lazy buffer with a pre-faulted buffer. It counts minor faults with `getrusage` and measures the time to touch the pages. On Linux it can also try `mlockall`; on other systems it falls back and says what it could not test.

Predict the result before running it. The lazy version should show more minor faults during the timed phase. The pre-faulted version should show most of its faults before the timer starts. The total work is similar; the placement in time is different. That difference is the point.

Do not compare only total elapsed time for the whole program. The lazy version may look faster overall because it did less work at startup. Measure the hot phase separately, and report both phases.

## Apply it to the controller

The controller should allocate its sample history, filter state, queues, and output buffers at startup. It should touch every page and lock the arena. If the platform supports explicit huge pages, the history and any large lookup table are candidates; a small state struct is not.

The controller should also avoid hidden allocations. A logging call that formats a string, a container that grows, or a library that creates a temporary buffer can fault inside the loop. Audit the hot path for allocation and first-touch behavior, not only for `malloc` in the source.

The next lesson adds topology. Even a resident, locked page can be physically far from the core that reads it.

## Practice

Run the page-fault lab with a 64 MB buffer. Record the fault count and the hot-phase time for lazy and pre-faulted allocation. Then try a smaller buffer that fits comfortably in cache. Does pre-faulting still matter? Explain the result using the cost of a fault relative to the work.

If you are on Linux, check `grep -i huge /proc/meminfo` and `/sys/kernel/mm/transparent_hugepage/enabled`. Do not change system settings just to make a graph look better; record the state and explain how it affects the experiment.

## Check your understanding

1. Why does `malloc` succeed without physical memory being assigned?
2. What does `mlockall` do, and what does it not do?
3. When can a huge page make latency worse?

**Answers:** (1) It reserves virtual address space; physical pages are assigned lazily on first touch or by an explicit policy. (2) It locks pages into memory but does not necessarily pre-fault them. (3) When allocation or compaction stalls, when memory is wasted, or when the working set does not need the larger coverage.

## Sources

- [Linux `mmap(2)`](https://man7.org/linux/man-pages/man2/mmap.2.html), [`mlock(2)`](https://man7.org/linux/man-pages/man2/mlock.2.html), and [`proc_pid_statm(5)`](https://man7.org/linux/man-pages/man5/proc_pid_statm.5.html) for the kernel behavior described here.
- [Linux transparent hugepage documentation](https://docs.kernel.org/admin-guide/mm/transhuge.html) for THP behavior and trade-offs.
- Ulrich Drepper, "What Every Programmer Should Know About Memory," for TLB and page-walk background.
- [Linux `perf` documentation](https://perf.wiki.kernel.org/) for separating page faults, TLB misses, and cache misses.
