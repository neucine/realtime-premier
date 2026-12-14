# 3.2 The SPSC ring

**Question:** How can two threads hand off work without a lock, a sleep, or a lost item?

The controller has exactly one producer of samples and exactly one consumer. That is a strong constraint, and it allows a simpler queue than a general-purpose lock-free structure. A **single-producer/single-consumer (SPSC) ring buffer** has one writer that owns the write index and one reader that owns the read index. The payload sits in a fixed array. Neither thread ever writes the other's index. The handoff uses acquire/release ordering instead of a mutex.

The ring is not a magic queue. It has a fixed capacity, a full/empty policy, and a correctness argument that depends on the memory model. This lesson builds that argument.

## Ownership is the core idea

In a lock-protected queue, both threads may touch the count, the head, the tail, and the storage. The lock makes those accesses mutually exclusive. In an SPSC ring, the ownership is divided:

- the producer writes the payload slot and the write index;
- the consumer reads the payload slot and writes the read index;
- each side reads the other's index only to check capacity.

There is no moment when two threads write the same index. That removes the read-modify-write contention and the need to sleep. It does not remove the need to order the payload write before the index publication.

![A producer and consumer with separate indices, payload slots, and cached copies of the other side's index.](../../diagrams/spsc-ring.svg)

*Figure 1. The producer owns `write_idx`; the consumer owns `read_idx`. The release store publishes the payload before the index, and the acquire load ensures the consumer reads the payload after the index. The cached indices reduce cross-core loads.*

## The memory-ordering argument

Modern compilers and CPUs reorder memory operations. Without an ordering constraint, the producer could make the new write index visible before the payload in the slot is visible. The consumer would see a non-empty ring and read stale or partial data.

The C11 solution is:

```c
// producer
size_t w = atomic_load_explicit(&ring->write_idx, memory_order_relaxed);
ring->slots[w & mask] = item;
atomic_store_explicit(&ring->write_idx, w + 1, memory_order_release);

// consumer
size_t w = atomic_load_explicit(&ring->write_idx, memory_order_acquire);
if (w == r) return false;
item = ring->slots[r & mask];
atomic_store_explicit(&ring->read_idx, r + 1, memory_order_release);
```

A **release** store guarantees that all memory operations before it, including the slot write, become visible before the store itself. An **acquire** load guarantees that later operations, including the slot read, see everything that happened before the matching release. The index load and store use `relaxed` when a thread reads its own index, because no other thread writes it.

This is not a proof for every implementation. The payload type must be safe to access concurrently under the language's rules, the indices must not overflow in a way that breaks the mask, and the full/empty check must be correct. The lab uses `uint64_t` payloads and a power-of-two capacity to keep the example small.

## Capacity, mask, and the full/empty distinction

A ring of capacity $C$ stores at most $C$ items. The slot index is `index & (C - 1)` when $C$ is a power of two. The bitwise mask replaces a division, which is useful in a hot loop.

The producer may write when the distance between `write_idx` and `read_idx` is less than $C$. The consumer may read when the two indices differ. The indices are monotonically increasing counters; the slot is their low bits. Do not use "head equals tail" alone to mean both full and empty unless you reserve one slot or keep an explicit count.

The lab uses the distance check. With 64-bit indices, overflow is not a practical concern for a long-running system, but the arithmetic must still be correct. A 32-bit index can wrap after about 4 billion items at high throughput; document the assumption or use a wider type.

## Cached indices

If the producer reads the consumer's `read_idx` on every push, it touches a cache line owned by the consumer. That cross-core load costs time and creates traffic. The optimization is to keep a local `cached_read_idx`. The producer checks its cache first and reloads the consumer's index only when the local view says the ring might be full.

The consumer does the same with `cached_write_idx`. The cache can be stale, but that only causes an unnecessary check or a temporary "full" result; it must never cause a write past the consumer. The reload uses acquire ordering so that the payload is visible when the producer decides there is space.

The cache does not change the correctness argument. It changes how often the other side's cache line is read. Measure the effect; on a small ring or a low-rate workload, the cache may not matter.

## Progress and fairness

The ring is wait-free for each operation in the sense that a push or pop completes in a bounded number of its own steps, assuming the other side eventually makes progress. It is not a fair scheduler and it does not guarantee that the consumer runs. If the producer is faster, the ring fills. If the consumer is faster, it spins or sleeps. The policy for those cases belongs to the next lesson.

Spinning deserves care. A busy-wait loop can consume a core and prevent other work from running. On an isolated core with a dedicated worker, spinning may be acceptable. On a shared core, it can starve the thread that would drain the queue. Use a CPU pause or yield instruction appropriate to the architecture, and measure the cost of spinning against the cost of sleeping.

## What the lab tests

The [SPSC lab](../../labs/03-spsc-ring/README.md) creates one producer and one consumer, transfers a fixed number of messages, and checks that every message arrives once, in order. It prints throughput and the final count. The correctness check is as important as the timing: a fast queue that loses or reorders items is not a queue.

The lab does not test multiple producers or consumers. It does not test a full ring under a slow consumer. It does not prove wait-free progress on every platform. Those are separate experiments. The next lesson adds the slow-consumer case.

## Apply it to the controller

The controller's sensor thread is the producer; the control thread is the consumer. The ring capacity should cover the largest burst the system must absorb, not the average rate. The producer should never allocate or block on the hot path. The consumer should have a policy for an empty ring and a policy for a full one.

If the control thread must always process the newest sample, a ring that preserves every old sample may be the wrong structure. An overwrite policy that keeps only the latest value may be better. That is an overload decision, not a queue implementation detail.

## Check your understanding

1. Why does the producer use a release store for `write_idx`?
2. Why is a cached read index safe even when it is stale?
3. What does the SPSC ring not guarantee?

**Answers:** (1) It ensures the payload write is visible before the index that publishes it. (2) A stale value can only cause an unnecessary capacity check or a temporary full result; it cannot allow a write past the consumer. (3) It does not guarantee a slow consumer keeps up, provide multi-producer support, or schedule the threads.

## Sources

- [C11 atomics and the memory model](https://en.cppreference.com/w/c/language/atomic) for acquire/release semantics.
- Maurice Herlihy and Nir Shavit, *The Art of Multiprocessor Programming*, for queue progress guarantees.
- [Linux kernel API documentation](https://docs.kernel.org/core-api/kernel-api.html) for implementation-level atomic examples, with the caveat that kernel and user-space rules differ.
- The [LMAX Disruptor](https://lmax-exchange.github.io/disruptor/) material for a production ring-buffer design and its trade-offs.
