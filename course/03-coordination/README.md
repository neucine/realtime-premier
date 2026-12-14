# Unit 3: Coordination without sleeping

**Problem carried in:** Unit 2 made each stage's data path more predictable. The producer still has to hand a sample to the consumer, and the consumer has to tell the producer that a slot is free. The first implementation uses a mutex and a condition variable. Most of the time it is fast. Occasionally the consumer sleeps, the producer waits for the kernel to wake it, and the handoff costs more than the remaining budget.

This unit replaces the sleep-and-wake handoff with explicit ownership and a bounded queue. Then it confronts the part that no queue can solve: what to do when the consumer is slower than the producer.

## Why the lessons appear in this order

1. [Why locks cost time](01-why-locks-cost-time.md) starts with the contended mutex. It separates the fast user-space path from the kernel sleep and wake, explains priority inversion, and shows why "the critical section is short" is not a latency argument.
2. [The SPSC ring](02-the-spsc-ring.md) replaces the lock with a queue that has exactly one producer and one consumer. It covers acquire/release ordering, cached indices, capacity, and the full/empty distinction. Run the [SPSC lab](../../labs/03-spsc-ring/README.md).
3. [When the consumer falls behind](03-when-the-consumer-falls-behind.md) asks what happens when demand exceeds capacity. It compares blocking, dropping, overwriting, and load shedding, and shows how buffer size changes latency even when throughput is unchanged.

**Checkpoint:** Prove the ring's ordering with a correctness check, measure its throughput, and explain why it is not a general-purpose queue. Then choose an overload policy and show what happens to latency and loss when the consumer is deliberately slowed down.

**Question handed to Unit 4:** The handoff inside the process is now bounded, but the sample still arrives through a kernel socket or device. The syscall, interrupt, and copy happen before the ring can help. What does that boundary cost, and when can we amortize or bypass it?
