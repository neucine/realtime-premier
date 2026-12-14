# Lab 4: Page faults and pre-faulting

This lab compares a lazily allocated buffer with one whose pages are touched before the timed phase. It counts minor and major faults with `getrusage` and reports the time for the hot phase.

The lab supports [Lesson 2.2](../../course/02-memory-and-determinism/02-virtual-memory-and-page-faults.md).

## Build and run

From the repository root:

```sh
make labs/04-page-faults/page_faults
./labs/04-page-faults/page_faults --mb 64
./labs/04-page-faults/page_faults --mb 64 --prefault
```

On Linux, add `--lock` to try `mlockall`. It may fail without sufficient `RLIMIT_MEMLOCK`; the program prints a warning and continues.

## Predict first

- Which run has more faults in the hot phase?
- Which run has more faults in the startup phase?
- Which run has a faster total time? Which has a faster hot phase?
- What happens with a buffer small enough to fit in cache?

The total time may favor the lazy run because it does less work at startup. The hot phase should favor the pre-faulted run. That difference is the reason to pre-fault: the work moves out of the deadline.

## Interpret

`getrusage` counts faults for the whole process, including the startup and the hot phase. The program prints both deltas and totals so that you can see the boundary. Do not attribute every fault to the buffer without a trace; the runtime, loader, and other allocations also fault.

A minor fault is not free. It still enters the kernel, allocates or maps a frame, and returns. A major fault may read from storage and is much slower. This lab usually exercises minor faults.

## Extend

- Compare 4 MB, 64 MB, and 512 MB buffers. At what size does the hot phase stop fitting in cache?
- Add `madvise(MADV_HUGEPAGE)` or an explicit huge-page mapping on Linux. Measure the TLB effect separately; the lab's fault counter does not show TLB misses.
- Run with `/usr/bin/time -v` and compare its fault counts with the program's.
- Move the buffer allocation inside a loop that runs once per sample. Predict the tail before running it.

Keep the machine, kernel, buffer size, page size, and raw output in an [experiment note](../../experiments/TEMPLATE.md).
