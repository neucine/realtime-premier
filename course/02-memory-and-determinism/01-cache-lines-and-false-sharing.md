# 2.1 Cache lines and false sharing

**Question:** If two threads update different counters, why can adding a second core make each thread slower?

Begin with a natural attempt at a parallel counter. Four worker threads each receive their own slot in an array. There is no lock and no shared variable: thread 0 writes `counts[0]`, thread 1 writes `counts[1]`, and so on. A simple model predicts four times the throughput. The measured result can be much worse.

The counters are independent in the source code. They are not independent in the hardware. A cache does not move one integer at a time; it moves a **cache line**, commonly 64 bytes. Several counters fit in one line. When one core writes its counter, the coherence protocol must invalidate or update the other core's copy of the whole line. The other core then waits to regain ownership before it can write its own counter. This is **false sharing**: independent variables interfere because they share a coherence unit.

## What a cache line is, and why it is the unit

A modern CPU has several levels of cache between the core and main memory. The exact sizes and latencies vary, but the pattern is stable: L1 is small and fast, L2 is larger and slower, L3 is shared by several cores, and DRAM is much larger and much slower. A load that misses L1 may hit L2, L3, another core's cache, or memory.

Caches are organized in lines because programs usually have **spatial locality**: if you read one element of an array, you are likely to read nearby elements soon. Fetching a whole line turns one miss into many useful hits. The same design creates false sharing when two threads write nearby but logically separate data.

The line size is not universal. Many x86-64 and Arm systems use 64 bytes, but some Apple Silicon and other Arm systems use 128 bytes, and the effective coherence granule can differ from the documented cache-line size. The course uses 64 bytes as a model and asks you to derive the real alignment from the target. A hard-coded `alignas(64)` is a hypothesis, not a law.

## Coherence in plain language

**Coherence** is the set of rules that keeps cached copies of shared memory compatible. A core that only reads a line may share it with other readers. A core that writes needs ownership or an up-to-date copy. If another core holds a modified copy, the hardware must transfer or invalidate it before the write can proceed.

You do not need the full MESI state machine to reason about the deadline. The useful model is:

- reads can be shared;
- writes require exclusive or updated ownership;
- ownership moves at line granularity;
- moving ownership costs time and interconnect traffic.

False sharing is a special case where the source code has no shared data, but the hardware sees a shared line. The cost appears as cache misses, coherence traffic, or simply longer execution time. A profiler may name the event differently on different processors.

![Two independent counters sharing one cache line, compared with each counter padded onto its own line.](../../diagrams/false-sharing.svg)

*Figure 1. In the packed layout, a write to `a` can invalidate the line containing `b`. Padding separates the counters so the hardware no longer treats them as one object. The diagram models a 64-byte line; the real size must be checked.*

## The first fix: pad the hot state

The simplest fix is to give each frequently written value its own line:

```c
struct alignas(64) Counter {
    _Atomic unsigned long long value;
    char padding[64 - sizeof(_Atomic unsigned long long)];
};
```

The padding is not there because the program needs the bytes. It is there to change the address mapping so that two writers do not share a coherence unit. The cost is memory. A million counters with 64-byte alignment use 64 MB instead of 8 MB. That can hurt a later scan, reduce cache residency, or increase allocation pressure. Padding is a trade-off, not a universal improvement.

There is a second fix that is often better: keep the count private in a register or a thread-local variable, and publish it once at the end. This removes the per-iteration shared write entirely. It changes the algorithm, not just the layout. For a reduction, private accumulation followed by a final combine is usually the right shape. For a progress counter that another thread must observe continuously, padding may be the better fit.

## A correct comparison

The [false-sharing lab](../../labs/02-false-sharing/README.md) compares packed and padded counters with the same number of updates per thread. It checks the final values, runs a warm-up, and reports several samples. The comparison is only meaningful if both versions do the same work. If the padded version performs fewer atomics, or the packed version uses a different loop, the timing difference is not evidence about false sharing.

Controls matter:

- **One thread:** there is no inter-core false sharing, so any gap is layout or overhead.
- **Packed, several threads:** the suspected case.
- **Padded, several threads:** the intervention.
- **Private accumulation:** removes hot shared writes, testing a different mechanism.
- **Read-only sharing:** readers may coexist in a shared state and show a smaller gap.

If packed is slower even with one active thread, something besides coherence changed, such as touching more memory or different generated code. If padded is slower, the padding may have hurt locality or increased the working set. A single timing gap does not prove a particular number of line transfers. A hardware counter or a cache-to-cache profiler can strengthen the claim.

## What the result does and does not show

The lab measures elapsed time for a fixed number of increments. It does not measure the coherence protocol directly. A large gap supports the hypothesis that line ownership is moving between cores. It does not prove the exact number of invalidations, and it does not tell you the cost on a different processor.

The result also depends on where the threads run. If the operating system schedules both threads on the same physical core, they time-share the cache through that core and the interference may drop. If simultaneous multithreading is enabled, two logical siblings may share L1 and L2, which changes the picture again. Record the thread count, affinity, and topology. A "four-thread" run on two physical cores is not the same experiment as four independent cores.

## Apply it to the controller

The controller has a producer thread that writes samples into a queue and a consumer thread that reads them. The queue's read and write indices are hot, but they are logically shared: the producer must publish the write index, and the consumer must publish the read index. Putting them in one cache line creates real contention, not false sharing. The fix is to separate the producer-owned index and the consumer-owned index onto different lines, and to cache the other side's index locally.

The controller also has per-thread statistics. Those are logically independent. If they sit next to one another in a metrics array, they can create false sharing. Moving each thread's statistics into its own padded slot, or aggregating them only at the end of a batch, removes that interference.

The next lesson adds a second layer: even if the line is in the right cache, the address translation may not be. A cache hit can still wait on a TLB miss or a page fault.

## Practice

Run the false-sharing lab with one, two, and four threads. Predict the packed-versus-padded gap at one thread before you run it. Then predict what happens at four. Keep the final counter values and the timing spread.

Change the number of updates per thread from a small value to a large value. At what point does thread creation stop dominating? Does the packed-versus-padded gap grow, shrink, or stay the same? Explain the direction using the coherence model.

## Check your understanding

1. Can two variables that never alias still interfere in a cache-coherent machine?
2. Why can padding improve writes but hurt a later scan?
3. Why is one timing run insufficient to prove false sharing?

**Answers:** (1) Yes, if they occupy the same coherence unit. (2) Padding spreads data out, increasing footprint and reducing locality. (3) A single run can be affected by scheduling, topology, and noise; controls and repeated samples are needed to support the mechanism.

## Sources

- David Patterson and John Hennessy, *Computer Architecture: A Quantitative Approach*, for cache organization and coherence.
- Ulrich Drepper, "What Every Programmer Should Know About Memory," for the cache-line and locality model.
- [C++ memory model](https://en.cppreference.com/w/cpp/language/multithread) and the C11 standard for data races and atomics.
- [Linux `perf c2c` documentation](https://man7.org/linux/man-pages/man1/perf-c2c.1.html) for cache-to-cache contention analysis.
