# 3.1 Why locks cost time

**Question:** The critical section takes 200 ns. Why can waiting for the mutex cost 20 µs?

The controller's producer and consumer share a queue protected by a mutex and a condition variable. The critical section is tiny: push an item, update a count, signal. In an uncontended run, the lock is a few atomic instructions in user space. In a contended run, the consumer may be asleep and the producer may have to enter the kernel to wake it. The wait is not the length of the critical section. It is the cost of getting the other thread scheduled again.

This lesson explains that cost without claiming that locks are always wrong. A mutex is a good tool when blocking is acceptable and the critical section is not on a deadline. The problem begins when the deadline is shorter than the scheduler's wake-up path.

## The fast path and the slow path

On Linux, a pthread mutex is usually built on a **futex** (fast user-space mutex). The common case is entirely in user space: an atomic compare-and-swap acquires the lock, and an atomic store releases it. No syscall occurs. If the lock is uncontended, the cost is small.

When a thread finds the lock held, it may spin briefly, then ask the kernel to put it to sleep. The kernel records the waiter, removes the thread from the run queue, and later wakes it when the lock is released. The wake-up involves a scheduler decision and a context switch. The waiting thread's caches may have been disturbed. The exact cost varies with the kernel, CPU, and load, but it is commonly microseconds, not nanoseconds.

The mutex is not "slow" in the abstract. It is slow in the specific case where a deadline-bound thread must wait for another thread to be scheduled. If the waiter is not on the critical path, the cost may not matter. If the waiter is the control loop, it does.

## Priority inversion

Consider three tasks on one core:

- a high-priority control task that needs a lock;
- a low-priority logging task that holds the lock;
- a medium-priority maintenance task that does not need the lock.

The control task becomes runnable, preempts the logging task, and blocks on the lock. The scheduler then runs the maintenance task because it is higher priority than logging. The logging task cannot release the lock until maintenance finishes. The high-priority task is effectively waiting behind a medium-priority task. This is **priority inversion**.

Priority inheritance temporarily raises the lock holder's priority to that of the highest waiter, so it can finish and release the lock. Priority ceiling protocols prevent the situation by assigning a ceiling priority to the resource. Both add complexity and can still leave a high-priority task waiting. A lock-free handoff avoids the inversion by removing the blocking resource, at the cost of a bounded queue and an explicit overload policy.

## Locks also serialize the cache line

A contended lock is a shared cache line. Every acquire and release writes to it. Under contention, the line moves between cores, and the atomic operation itself becomes a serialization point. This is real contention, not false sharing: the threads genuinely need the same lock. Padding cannot fix it. Reducing the number of lock operations, partitioning the data, or removing the shared resource can.

A "short" critical section can still be a long serialization point if every thread must pass through it. If ten threads each hold the lock for 200 ns, the throughput ceiling is roughly one item per 200 ns, regardless of how many cores are available. The lock turns a parallel workload into a sequential one at that point.

## What a lock-free queue does and does not fix

A single-producer/single-consumer (SPSC) ring removes the lock from the handoff. The producer and consumer each own one index, and the payload moves through slots. There is no sleeping, no scheduler wake-up, and no priority inversion between the two threads. The producer can make progress even if the consumer is delayed, until the ring fills.

It does not remove the need for a policy when the ring is full. It does not make a slow consumer fast. It does not provide a general multi-producer or multi-consumer queue. It does not eliminate memory-ordering costs; it replaces a lock with acquire/release operations that are cheaper but still matter.

The ring is also not automatically faster for a workload that is not contended. A mutex that never sleeps may be cheaper than a ring with extra copies and index management. Measure the actual path. The benefit of the ring is predictability under contention, not a universal speedup.

## A worked delay

Suppose the producer has 300 µs left in its budget. It finds the mutex held. The holder is descheduled, and the producer enters the kernel to sleep. The wake-up takes 8 µs, the scheduler runs another task for 40 µs, and the producer finally acquires the lock. The handoff has consumed 48 µs, and the producer still has to do its work. If the remaining budget was 300 µs, the handoff used 16% of it. If the scheduler delay is 200 µs, the deadline is already lost.

The critical section's 200 ns is irrelevant to that failure. The relevant cost is the wait and the wake-up. This is why a latency budget must include a term for synchronization and interference, not only for instructions.

## When to keep the lock

Keep a mutex when:

- the wait is not on a hard deadline;
- the critical section is short and the lock is rarely contended;
- blocking is the correct behavior when the resource is busy;
- the alternative would add more complexity than the deadline justifies.

Replace it when:

- a deadline-bound thread can block behind a non-deadline thread;
- contention turns the critical section into a serialization point;
- the wake-up path is a measured part of the tail;
- the data flow has a natural single producer and single consumer.

The next lesson builds the replacement.

## Check your understanding

1. Why can an uncontended mutex be cheap while a contended one is expensive?
2. What is priority inversion?
3. Does an SPSC ring eliminate all waiting?

**Answers:** (1) The uncontended path stays in user space; the contended path may sleep and wake through the kernel. (2) A high-priority task waits for a low-priority lock holder while a medium-priority task prevents the holder from running. (3) No; it bounds the handoff, but the consumer can still fall behind and the ring can fill.

## Sources

- [`futex(2)`](https://man7.org/linux/man-pages/man2/futex.2.html) for the fast and slow paths.
- [Linux `futex(2)`](https://man7.org/linux/man-pages/man2/futex.2.html) for the kernel interface.
- Maurice Herlihy and Nir Shavit, *The Art of Multiprocessor Programming*, for progress guarantees and lock-free reasoning.
- Jane W. S. Liu, *Real-Time Systems*, for priority inversion and inheritance.
