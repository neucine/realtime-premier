# Unit 2: Memory and determinism

**Problem carried in:** Unit 1's budget attributes part of the missed deadline to page faults and cache-line transfers. The controller's data is logically ready, but the hardware still spends time finding it, translating its address, or waiting for another core to release a line. The code did not ask for a disk read or a lock. The memory system added the delay anyway.

This unit follows one sample from a virtual address to a physical location. It separates three events that are often confused: a cache miss, a translation lookaside buffer (TLB) miss, and a page fault. Then it changes the placement of the data and the thread so that the common path has fewer surprises.

## Why the lessons appear in this order

1. [Cache lines and false sharing](01-cache-lines-and-false-sharing.md) starts with the smallest unit the hardware moves. Two independent counters share a line and slow each other down. Run the [false-sharing lab](../../labs/02-false-sharing/README.md) here.
2. [Virtual memory and page faults](02-virtual-memory-and-page-faults.md) moves to the address translation layer. Lazy allocation creates faults inside the loop; a large scan can overflow the TLB. The fix is to pre-fault, lock, and choose a page size deliberately. Run the [page-fault lab](../../labs/04-page-faults/README.md).
3. [NUMA and data placement](03-numa-and-data-placement.md) widens the view to the whole machine. Local and remote memory are not equally far away, and a thread can be scheduled away from its buffers. Place the thread, its memory, and its device on the same node.

**Checkpoint:** Explain the difference between a page fault, a TLB miss, and a cache miss, and show which one your measurement actually observed. Then show one placement change that reduced the tail without making another workload worse.

**Question handed to Unit 3:** The data path is more predictable, but the producer and consumer still need to exchange work. A lock or a condition variable can put a thread to sleep and wake it through the kernel. How do we hand off work without that unpredictable wait?
