# 4.1 The price of a syscall

**Question:** A `read` takes a few hundred nanoseconds when the data is cached. Why does the same call sometimes take tens of microseconds?

A syscall is a controlled transition from user space into the kernel. The CPU saves state, switches privilege level, validates arguments, performs the requested work, and returns. That path is not free, but the transition itself is only one part of the cost. The rest comes from what the operation must do: copy data, wait for a device, take a lock, or wake a thread.

The controller's receive path calls `recv` once per packet. At 1,000 packets per second, the per-call cost is amortized over the period. At 100,000 packets per second, the same call is a large fraction of the budget. The question is not "are syscalls slow?" It is "how many times do we cross the boundary, and what happens on the other side?"

## Follow one receive

![A synchronous I/O path crossing the user-kernel boundary for each operation, compared with a shared-ring path that batches requests and completions.](../../diagrams/io-path.svg)

*Figure 1. The synchronous path pays for a boundary crossing, validation, copying or pinning, device work, an interrupt, and a return. The `io_uring` path amortizes the crossings and uses registered buffers, but it still pays for the device work and the completion path.*

The details depend on the device and the kernel, but a typical socket receive involves:

1. **Transition:** the `syscall` instruction enters the kernel.
2. **Validation:** the kernel checks the file descriptor, buffer address, length, and permissions.
3. **Wait or poll:** if no data is ready, the thread may sleep and be woken by a network interrupt, or it may return `EAGAIN`.
4. **Copy:** the kernel copies data from a kernel buffer into the user buffer, unless a zero-copy path is in use.
5. **Wake-up:** if the thread slept, the scheduler must run it again.
6. **Return:** the kernel restores state and returns to user space.

A cached file read on a fast path may skip the device wait and the copy is small. A network read under load may include interrupt handling, softirq processing, queueing, and a scheduler wake-up. The same syscall name covers very different costs.

## Measure the path, not the legend

Useful tools:

- `strace -c` counts syscalls and time, but its tracing overhead changes the timing.
- `perf trace` samples syscalls with less overhead, still not free.
- `perf stat` can count context switches, CPU migrations, and cache misses around the workload.
- `bpftrace` can measure the time between a syscall entry and exit, or between a wake-up and the next run.
- Application-level timestamps around the call measure the end-to-end effect, including the wait for data.

Do not compare a traced run with an untraced run and attribute the difference to the syscall. Tracing adds work. Use the trace to find the path, then measure the application with the trace off.

## Batch to amortize the boundary

If one syscall costs $c$ and the useful work per item is $s$, the per-item cost of one syscall per item is $c + s$. If one syscall handles $b$ items, the per-item cost is $c/b + s$. For a fixed $c$, larger batches reduce the boundary overhead. The first item in the batch may wait longer, so batching trades latency for throughput.

This is why `readv`, `writev`, `recvmmsg`, `sendmmsg`, and batched `io_uring` submissions exist. They do not make the device faster. They reduce the number of transitions and the per-item overhead.

The batch size should come from the deadline and the arrival pattern. If ten packets arrive together every millisecond, processing them as a batch may be efficient. If one packet must be answered immediately, waiting for nine more is a latency bug. A common design is to process what is available up to a limit, then return to the deadline.

## Copying and zero-copy

A copy is work: it reads from one location and writes to another, consuming cache and memory bandwidth. For small messages, the copy may be cheaper than the complexity of avoiding it. For large transfers, it can dominate.

**Zero-copy** usually means avoiding a copy between kernel and user space, not avoiding all data movement. A zero-copy network path may still copy within the device or the application. `mmap` can map a file into the address space, but a page fault may occur on first access. `sendfile` can move data between file descriptors without a user-space buffer, but the kernel still does work. `io_uring` with registered buffers avoids repeated pinning, not necessarily the copy itself.

State exactly which copy is removed. "Zero-copy" without a boundary is a marketing phrase, not a measurement.

## The interrupt and wake-up tail

The worst-case syscall cost often comes from waiting, not executing. A thread that sleeps on a socket is at the mercy of the interrupt path and the scheduler. The interrupt may be routed to a busy core, the softirq may run later, and the wake-up may wait behind other tasks. A polled design avoids the sleep but burns CPU. The choice depends on the deadline and the core budget.

This is the bridge to Unit 5: even a fast syscall path can be delayed by the operating system's scheduling and interrupt decisions. Before changing the kernel configuration, measure how much of the tail is actually in the syscall path.

## Apply it to the controller

The controller can receive samples in three ways:

- one blocking `recv` per sample, with a wake-up each time;
- a non-blocking `recv` loop with a small sleep or poll;
- a polled or batched path that drains several samples per boundary crossing.

The first is simple and has a scheduler wake-up in the tail. The second avoids sleeping but may spin. The third reduces per-sample overhead but adds batch latency. Choose based on the deadline, the arrival pattern, and the cost of a missed sample. Measure all three if the input rate is high enough to matter.

## Check your understanding

1. Why can the same syscall have very different costs on different runs?
2. How does batching reduce per-item overhead, and what does it cost?
3. What does "zero-copy" usually mean?

**Answers:** (1) Cache state, device readiness, interrupt routing, and scheduling change the work and the wait. (2) It amortizes the boundary crossing over several items, at the cost of waiting for the batch and using more buffer space. (3) Avoiding a copy between kernel and user space, not eliminating all data movement.

## Sources

- [Linux `syscall(2)`](https://man7.org/linux/man-pages/man2/syscall.2.html) and [`recv(2)`](https://man7.org/linux/man-pages/man2/recv.2.html) for the interface and behavior.
- Brendan Gregg, *Systems Performance*, for syscall and I/O tracing methodology.
- [Linux `perf` documentation](https://perf.wiki.kernel.org/) and [`bpftrace`](https://bpftrace.org/) for measurement tools.
- [Linux `sendfile(2)`](https://man7.org/linux/man-pages/man2/sendfile.2.html) and [`mmap(2)`](https://man7.org/linux/man-pages/man2/mmap.2.html) for zero-copy-adjacent mechanisms.
