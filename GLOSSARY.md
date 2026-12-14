# Glossary

Terms are listed in the order they become useful in the course. Each entry gives the plain meaning first, then the distinction that matters when reasoning about a deadline.

## A–C

**Acquire operation.** A load or read-modify-write that prevents later memory operations from moving before it. In a ring buffer, the consumer uses an acquire load of the producer's index so that the payload written before the index update is visible.

**Backpressure.** A rule that slows or rejects a producer when the next stage cannot keep up. Without backpressure, a bounded queue fills and the system must drop, overwrite, block, or grow without limit.

**Cache line.** The fixed-size block, commonly 64 bytes, that a cache moves and tracks. A program may request one byte and receive the whole line. The exact size and coherence rules are machine-specific.

**Cache miss.** A load or store that does not find the requested line in the cache level being checked. A miss may be served by another cache, local memory, remote memory, or disk, with very different costs.

**Coherence.** The rules that keep cached copies of shared memory compatible across cores. Coherence usually operates at cache-line granularity, which is why two independent variables can interfere.

**Completion queue (CQ).** In `io_uring`, the shared ring where the kernel posts results of completed operations. The application consumes completion entries.

**Context switch.** A change from one execution context to another. A voluntary switch may happen when a thread sleeps on a lock or I/O; an involuntary switch happens when the scheduler preempts a running thread. Both can add delay and disturb caches.

**Coordinated omission.** A measurement error that skips samples during a stall. If a service is late and the client waits before sending the next request, the slow period is under-represented in the latency distribution. The fix is to record the delay from the intended schedule, not only from the actual send time.

**Cyclic executive.** A simple real-time structure with a fixed repeating schedule: read inputs, compute, write outputs, wait for the next period. Its timing is easy to reason about when every job fits inside its slot.

## D–H

**Deadline.** The time by which a result must be available. A hard deadline must never be missed; a firm deadline makes a late result useless; a soft deadline allows degraded value after lateness.

**Determinism.** In this course, the property that the same input and schedule produce a bounded range of completion times. It does not mean the program always takes exactly the same time; it means the worst case is understood and acceptable.

**False sharing.** Interference between threads that write independent variables which happen to share a coherence unit, usually a cache line. The threads do not share a logical variable, but the hardware still transfers ownership of the line.

**Futex.** A Linux kernel primitive used to implement fast user-space locking. An uncontended lock can stay in user space; a contended waiter may enter the kernel and sleep. The wake-up path is a source of latency.

**Huge page.** A memory page larger than the usual 4 KB, commonly 2 MB or 1 GB on x86-64. A huge page covers more memory with one translation entry, reducing TLB pressure, but it can waste memory and change allocation behavior.

**Housekeeping core.** A core reserved for the operating system, interrupts, logging, and ordinary processes, so that isolated cores can run time-critical work with fewer interruptions.

## I–M

**Interrupt (IRQ).** A signal that causes the CPU to stop its current work and run a handler. Interrupts are necessary for I/O, but an interrupt on a time-critical core is a source of jitter.

**Isolated core.** A core removed from the general scheduler's load balancing, usually with `isolcpus` or a cpuset partition. Isolation reduces interference; it does not make the core immune to every interrupt or kernel thread.

**Jitter.** Variation in the time a task takes or the time it starts. A system can have a good mean and poor jitter. Real-time requirements are usually statements about jitter and the tail, not the mean.

**Latency.** The time from a defined start event to a defined end event. Always state both ends: network-to-application, application-to-actuation, or wake-up-to-first-instruction.

**Latency budget.** A breakdown of the deadline into stages, overheads, and reserve. It is a planning tool and a diagnostic checklist, not a guarantee.

**Memory barrier.** A compiler or hardware constraint on the order in which memory operations become visible. Acquire and release operations are the common building blocks for lock-free communication.

**Minor page fault.** A fault that maps an already available physical page into the process's page table, often on first touch of lazily allocated memory. It is cheaper than disk I/O but still microseconds of kernel work.

**mlockall.** A Linux call that locks current and future pages of a process into physical memory, preventing them from being swapped out. It does not pre-fault every page; touching the pages is still required.

## N–R

**NUMA node.** A group of processors and memory that are closer to each other than to another group. Accessing memory on a remote node has higher latency and lower bandwidth than local access.

**Overload policy.** The rule that decides what happens when demand exceeds capacity: block the producer, drop the newest item, overwrite the oldest, process a summary, or reject the work. The policy must be chosen before the queue fills.

**Page fault.** A trap caused by a memory access that cannot be completed with the current page table. A minor fault needs a mapping; a major fault needs data from storage. Both interrupt the hot path.

**Page table.** The data structure that maps virtual addresses to physical frames. A translation lookaside buffer (TLB) caches recent translations.

**PREEMPT_RT.** A Linux kernel configuration that makes most kernel code preemptible, reducing worst-case scheduling latency at some cost in throughput. It is useful when real-time threads must call into the kernel.

**Priority inversion.** A high-priority task waits for a resource held by a low-priority task, while a medium-priority task prevents the low-priority task from running. Priority inheritance or priority ceiling protocols can bound the problem.

**Producer–consumer queue.** A buffer that carries items from a producer to a consumer. A single-producer/single-consumer (SPSC) queue has exactly one writer and one reader, which allows a simpler and faster design than a general queue.

**Rate-monotonic scheduling.** A fixed-priority policy that gives shorter-period tasks higher priority. Under its assumptions, it has a known utilization bound; real systems often violate those assumptions.

**Real-time system.** A system whose correctness depends on when a result is produced, not only on the result. The definition says nothing about speed; a slow system can be real-time if its deadlines are met.

## S–Z

**Scheduling latency.** The delay between a task becoming runnable and the CPU beginning to execute it. It includes time waiting for the scheduler, for a higher-priority task, or for an interrupt handler to finish.

**Submission queue (SQ).** In `io_uring`, the shared ring where the application places requests for the kernel to perform.

**Syscall.** A controlled transition from user space into the kernel to request a service. It saves state, validates arguments, performs work, and returns. Its cost is small in isolation and significant when repeated on a tight deadline.

**Tail latency.** The high end of a latency distribution, such as the 99th, 99.9th, or 99.99th percentile. The tail is where rare scheduling, memory, and queueing events appear.

**Throughput.** The amount of useful work completed per unit time. A design can improve throughput by batching while making an individual item wait longer.

**Translation lookaside buffer (TLB).** A small cache of virtual-to-physical translations. A TLB miss triggers a page-table walk, which may itself miss in cache.

**Transparent huge pages (THP).** A Linux feature that tries to use huge pages automatically. Background compaction can introduce unpredictable stalls, so real-time systems often disable it and allocate explicit huge pages instead.

**Wait-free.** A progress guarantee that every operation completes in a bounded number of its own steps, regardless of other threads. A bounded SPSC ring can be wait-free for each side under a fixed capacity and a stated full/empty policy.

**Worst-case execution time (WCET).** An upper bound on how long a piece of code can take on a specified platform. WCET analysis is difficult on modern out-of-order processors with caches and interrupts; measured maxima are not proofs.
