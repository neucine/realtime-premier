# Sources

This page lists the main sources for each unit and what they were used for. The lessons are original explanations; the sources supply evidence, primary definitions, and deeper treatments. Links were checked against the current documentation at the time of writing. Kernel and hardware behavior changes, so recheck version-specific claims on the target.

## General method

- Brendan Gregg, *Systems Performance: Enterprise and the Cloud*. Use for workload characterization, measurement boundaries, tracing method, and the discipline of keeping raw data.
- Brendan Gregg, *BPF Performance Tools*. Use for `bpftrace` and off-CPU analysis.
- [Compute Premier](https://github.com/neucine/compute-premier). Use for the predict–measure–explain lab pattern and the distinction between measured, modeled, and assumed numbers. Compute Premier asks a throughput question; this course asks a deadline question.

## Unit 1: the deadline

- Giorgio Buttazzo, *Hard Real-Time Computing Systems*. Use for hard, firm, and soft deadlines; periodic-task reasoning; and the difference between average and worst-case analysis.
- Jane W. S. Liu, *Real-Time Systems*. Use for deadline-driven budgeting, scheduling assumptions, and priority inversion.
- Leonard Kleinrock, *Queueing Systems, Volume 1*. Use for the utilization and waiting-time model.
- John D. C. Little, "A Proof for the Queuing Formula: L = λW," *Operations Research*, 1961. Use for the backlog relationship.
- Gil Tene, "How NOT to Measure Latency." Use for coordinated omission and the warning that averages hide stalls.
- [Linux `sched(7)`](https://man7.org/linux/man-pages/man7/sched.7.html). Use for the scheduler policies referenced in the budget example.

## Unit 2: memory

- Ulrich Drepper, "What Every Programmer Should Know About Memory." Use for cache lines, locality, TLB behavior, and the memory hierarchy.
- David Patterson and John Hennessy, *Computer Architecture: A Quantitative Approach*. Use for cache organization and coherence.
- [Linux memory management documentation](https://docs.kernel.org/mm/). Use for page faults, page tables, and address-space behavior.
- [Linux transparent hugepage documentation](https://docs.kernel.org/admin-guide/mm/transhuge.html). Use for THP trade-offs.
- [Linux NUMA memory policy](https://docs.kernel.org/admin-guide/mm/numa_memory_policy.html) and [`numactl(8)`](https://man7.org/linux/man-pages/man8/numactl.8.html). Use for first-touch, binding, and interleaving.
- [`perf c2c`](https://man7.org/linux/man-pages/man1/perf-c2c.1.html). Use for cache-to-cache contention analysis.

## Unit 3: coordination

- Maurice Herlihy and Nir Shavit, *The Art of Multiprocessor Programming*. Use for progress guarantees, queues, and lock-free reasoning.
- [C11 atomics and memory model](https://en.cppreference.com/w/c/language/atomic). Use for acquire/release semantics.
- [`futex(2)`](https://man7.org/linux/man-pages/man2/futex.2.html). Use for the fast and slow paths of a contended lock.
- [LMAX Disruptor](https://lmax-exchange.github.io/disruptor/). Use as a production example of a ring-buffer design and its trade-offs.
- Martin Thompson's writing on queues and backpressure. Use for the distinction between buffering and flow control.

## Unit 4: I/O

- Jens Axboe, "Efficient IO with io_uring." Use for the original design and the shared-ring model.
- [`io_uring(7)`](https://man7.org/linux/man-pages/man7/io_uring.7.html). Use for the current interface, restrictions, and polling modes.
- [liburing](https://github.com/axboe/liburing). Use for the user-space library and examples.
- [AF_XDP documentation](https://docs.kernel.org/networking/af_xdp.html). Use for UMEM and the redirect path.
- [DPDK programmer's guide](https://doc.dpdk.org/guides/prog_guide/). Use for poll-mode drivers and huge-page requirements.
- [SPDK documentation](https://spdk.io/doc/). Use for user-space NVMe.
- [Linux RDMA documentation](https://docs.kernel.org/infiniband/). Use for the kernel-side verbs model; vendor documentation covers device specifics.

## Unit 5: the operating system

- [Linux kernel command-line parameters](https://docs.kernel.org/admin-guide/kernel-parameters.html). Use for `isolcpus`, `nohz_full`, `rcu_nocbs`, and related options.
- [Linux real-time documentation](https://docs.kernel.org/core-api/real-time/). Use for `PREEMPT_RT`, latency tuning, and diagnostics.
- [Linux cgroup v2 documentation](https://docs.kernel.org/admin-guide/cgroup-v2.html). Use for cpuset partitions.
- [`cyclictest` and `rt-tests`](https://git.kernel.org/pub/scm/utils/rt-tests/rt-tests.git/). Use for wake-up latency measurement.
- `oslat` from the real-time test suite. Use for operating-system latency under load.
- [Linux `taskset(1)`](https://man7.org/linux/man-pages/man1/taskset.1.html). Use for affinity.

## Unit 6: proof

- Brendan Gregg, *Systems Performance* and *BPF Performance Tools*. Use for tracing, profiling, and off-CPU analysis.
- [Linux `perf` documentation](https://perf.wiki.kernel.org/). Use for `perf stat`, `perf sched`, and `perf record`.
- [bpftrace documentation](https://bpftrace.org/). Use for tracepoint and kprobe syntax.
- [Linux ftrace documentation](https://docs.kernel.org/trace/). Use for tracefs and event tracing.
- [Architecture decision records](https://adr.github.io/). Use for the record format and the practice of capturing context.
- NASA/SP-2016-6105 Rev 2, *NASA Systems Engineering Handbook*. Use for the discipline of requirements, evidence, and risk, adapted to a small software system.

## A note on claims

The course distinguishes four kinds of statement:

- **Documented:** a standard, manual, paper, or kernel document states it.
- **Measured:** observed on the named machine with the named workload.
- **Modeled:** predicted from a formula with stated assumptions.
- **Unknown:** not measured; the lesson says what would be needed.

If a lesson uses a number as an example, it is labeled as an example. The labs are where the numbers become evidence about a specific machine.
