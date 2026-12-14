# Curriculum

The course follows one question through increasing scope: **why did this task miss its deadline, and what would make the next run more predictable?**

The running example is a 1 kHz control loop. A sensor sample arrives every 1,000 µs. The program must filter it, compute a control output, and hand that output to the actuator before the next sample. The average case is comfortable. The deadline is still missed occasionally. Each unit removes one source of uncertainty and reveals the next.

![The problem chain follows one control loop from a missed deadline through measurement, memory placement, coordination, I/O, operating-system interference, and an evidence-based operating decision.](diagrams/problem-chain.svg)

*Figure 1. Each answer exposes the condition that makes it insufficient. A failed measurement can send the learner back to an earlier layer.*

| Unit | Problem inherited from the previous unit | New capability | Limit handed forward |
| --- | --- | --- | --- |
| 1. The deadline, not the average | The loop misses 1 in 10,000 deadlines while the mean is 200 µs | Latency budget, tail measurement, queueing estimate | The budget says where time goes, not how to remove it |
| 2. Memory and determinism | Page faults and cache-line transfers consume the budget | Pre-faulting, huge pages, cache-aware placement, NUMA-aware allocation | Data is ready, but stages still wait for one another |
| 3. Coordination without sleeping | A mutex wake-up can cost longer than the remaining budget | Ownership, SPSC ring buffers, backpressure, overload policy | In-process handoff is bounded, but the packet still crosses the kernel |
| 4. I/O on a deadline | Syscalls, interrupts, and copies add uncontrolled delay | Batching, registered buffers, `io_uring`, bypass decision | The kernel can still preempt, migrate, or interrupt the hot path |
| 5. The operating system | Scheduler ticks, IRQs, and power states add jitter | Core isolation, IRQ affinity, priorities, RT-kernel choice | The configuration looks plausible, but is it proven? |
| 6. Proof and operation | A tuned system can still fail under a different load | Tail study, tracing, regression checks, decision record | Evidence can reverse an earlier design choice |

## Unit summaries

### 1. The deadline, not the average

Start with the failure: a 1 ms loop whose mean is 200 µs but whose 99.99th percentile is 1.8 ms. Learn why mean and even p99 can hide the failures that matter. Build a latency budget that subtracts every stage from the deadline. Measure a periodic wake-up with a histogram instead of a stopwatch.

**Checkpoint:** Given a deadline and a measured latency distribution, state whether the system meets it, which percentile is relevant, and which stage has the least evidence.

**Handoff:** The budget identifies memory stalls, but does not explain how to remove them.

### 2. Memory and determinism

Follow one sample through virtual memory into a cache line. See how lazy allocation injects page faults, how a small TLB turns a scan into a page-table walk, and how two independent writes can fight over one coherence unit. Then place the data deliberately: pre-fault at startup, lock pages, choose page size, separate hot writable state, and keep a thread near its memory.

**Checkpoint:** Explain the difference between a page fault, a TLB miss, and a cache miss, and show which one your measurement actually observed.

**Handoff:** The data path is predictable, but producer and consumer still need to exchange work.

### 3. Coordination without sleeping

Begin with a mutex-protected queue that occasionally wakes a thread through the kernel. Replace it with a bounded single-producer/single-consumer ring buffer built from acquire/release atomics. Then confront the part that atomics do not solve: what happens when the consumer is slower than the producer. Choose a policy: block, drop, overwrite, or shed load.

**Checkpoint:** Prove the ring's ordering with a correctness check, measure its throughput, and explain why it is not a general-purpose queue.

**Handoff:** The handoff inside the process is bounded, but every packet still enters through the kernel.

### 4. I/O on a deadline

Price a syscall: privilege transition, validation, copying, interrupt, and wake-up. Batch work to amortize the transition, register buffers to remove repeated pinning, and use `io_uring` to share submission and completion rings with the kernel. Then decide whether full bypass (AF_XDP, DPDK, SPDK, RDMA) is justified. Bypass moves complexity into your program; it does not delete it.

**Checkpoint:** Compare a synchronous copy with a batched ring submission using the same bytes and correctness check, and state when the added complexity pays for itself.

**Handoff:** I/O is cheaper, but the operating system can still take the core away.

### 5. The operating system

See how the scheduler, timer tick, interrupts, power management, and simultaneous multithreading add delay. Partition the machine into housekeeping cores and isolated cores. Route interrupts away from the hot path, disable deep idle states, and choose between a real-time kernel and a fully user-space polling design. Measure the result with `cyclictest`, `oslat`, and tracepoints.

**Checkpoint:** Produce an isolation checklist with observed values, not just a copied kernel command line.

**Handoff:** The configuration is plausible, but plausible is not proof.

### 6. Proof and operation

Measure the tail under realistic load, including bursts that an idle benchmark misses. Use `perf`, `bpftrace`, and `/proc` to connect a symptom to a cause. Add regression checks that fail when a future change reintroduces jitter. Write a decision record that separates measured facts, assumptions, cost, and operational risk.

**Checkpoint:** Defend a design for the 1 kHz loop using an end-to-end distribution, a trace of the worst case, and a written account of what remains unknown.

## Learning passes

**First pass:** read each lesson and run its lab. Keep the output.

**Second pass:** change one factor, such as sample count, buffer size, core count, or page size. Predict the result before running it.

**Third pass:** test the model on a different machine or workload shape. Decide whether the earlier conclusion still holds.

These are competency passes, not fixed weeks.

## Cross-cutting questions

- What is the deadline, and which percentile of the distribution must meet it?
- Where does each microsecond go between arrival and actuation?
- Which delays are bounded by design, and which are observed only on this machine?
- What happens when the producer outruns the consumer?
- Which kernel or hardware boundary is still on the hot path?
- What evidence would change the design decision?

## Capstone evidence

Provide:

- a correct reference implementation and an input generator;
- a machine and software manifest;
- raw latency measurements with warm-up and sample count;
- a latency budget with measured and estimated terms;
- a trace or profile of the worst observed case;
- an overload policy and a failure test;
- a decision record with cost, risk, and sensitivity to the assumptions.
