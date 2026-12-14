# 2.3 NUMA and data placement

**Question:** The page is resident and the cache is warm. Why is the access still slower on one core than another?

On a small laptop, all memory is roughly the same distance from every core. On a multi-socket server or a multi-chiplet processor, it is not. Memory is attached to a **NUMA node**: a group of cores and memory that are closer to each other than to another group. A core can access local memory, remote memory, or a device attached to a different node. The local path is shorter and has more bandwidth.

The controller's 64 MB history may be resident and locked, yet a worker pinned to core 18 can be reading memory attached to node 0 while its own node is 1. Every access crosses the interconnect. The latency is still bounded, but the bound is larger. Under load, the interconnect can also become congested.

## First touch decides placement

Linux generally places a page on the node where it is first touched, subject to the process's memory policy. If the main thread allocates and initializes the whole arena before the worker threads start, the arena may all land on the main thread's node. If the worker later runs on a different node, every access is remote.

This is why "allocate on the worker" is not enough. You must also control *where* the allocation is first touched and *where* the worker runs. A common pattern is:

1. Pin each worker to a core on the target node.
2. Allocate or first-touch that worker's buffers from the same thread.
3. Bind the memory policy to the node, or use a local allocator.
4. Verify the placement with `numactl`, `numastat`, or `/proc/<pid>/numa_maps`.

If the buffer is shared by workers on different nodes, first touch cannot make it local for everyone. You need to decide whether to replicate it, partition it, or accept remote access. That is a data-layout decision, not a tuning flag.

## Device locality

A network card or storage device is attached to a PCIe root complex, which is usually associated with a NUMA node. If the NIC is on node 0 and the worker is on node 1, packet buffers cross the interconnect twice: once from the device to memory, and again when the worker reads them. The same applies to a GPU or an accelerator.

Check the device's NUMA node before choosing a core. On Linux, `/sys/class/net/<interface>/device/numa_node` and `lspci -vv` can show the topology. A worker on the device's node with memory on the same node has the shortest path. This is one reason a "fast" core is not always the right core.

## The placement checklist

For each hot thread and buffer, record:

- the thread's CPU affinity and NUMA node;
- the buffer's NUMA node and page size;
- the device's NUMA node, if I/O is involved;
- whether the memory is local, remote, or interleaved;
- the observed latency difference between local and remote access.

Do not assume that `numactl --interleave=all` is a fix. Interleaving spreads pages across nodes, which can improve aggregate bandwidth for a large streaming workload but adds remote accesses for a latency-sensitive one. The right policy depends on the access pattern.

![Housekeeping cores, isolated cores, device interrupts, and memory locality on one machine.](../../diagrams/isolation-layout.svg)

*Figure 1. Placement is a set of agreements: the worker, its memory, and its device should be on the same node, while housekeeping work and interrupts stay elsewhere. Unit 5 revisits the scheduling side of this diagram.*

## Apply it to the controller

The controller's lifecycle can encode placement:

1. Read the topology at startup.
2. Choose a housekeeping node and an isolated node.
3. Pin the control thread and its buffers to the isolated node.
4. Pin the network or sensor interface's interrupts to the housekeeping node, unless the device is local and the driver supports directed interrupts.
5. Verify the actual placement at runtime.

If the machine has only one node, the checklist still matters: it proves that you checked, and it prevents a configuration from silently assuming a topology that is not there.

## Measure the difference

A simple experiment reads a large array from a pinned thread while varying the memory policy: local, remote, and interleaved. Record the distribution, not only the mean. The local case should have a lower median and a tighter tail; the remote case may show a larger spread under interconnect load.

Be careful not to compare different amounts of work. A remote read that hits in cache may be faster than a local read that misses. Use a working set large enough to exceed the caches, and verify the placement before interpreting the timing.

## Practice

On a NUMA machine, run a pointer-chase or streaming read with `numactl --cpunodebind=0 --membind=0`, then with `--membind=1`. Record median and p99. On a single-node machine, write the commands you would run and explain what each would show. Do not invent the numbers.

Then take the controller's buffers and list which ones are per-worker, which are shared, and which are device-visible. For each, choose a placement policy and a verification command.

## Check your understanding

1. Why can a resident page still be slow to access?
2. What does first-touch placement mean?
3. Why is interleaving not a universal fix?

**Answers:** (1) It may be on a remote NUMA node or behind a congested interconnect. (2) The page is placed on the node where it is first written or read, subject to policy. (3) It improves aggregate bandwidth for some streaming patterns but adds remote latency for others.

## Sources

- [Linux NUMA memory policy documentation](https://docs.kernel.org/admin-guide/mm/numa_memory_policy.html) for first-touch, binding, and interleaving.
- [`numactl(8)`](https://man7.org/linux/man-pages/man8/numactl.8.html) for the practical commands.
- [Linux PCI topology and NUMA](https://docs.kernel.org/PCI/pci.html) for device locality.
- Ulrich Drepper, "What Every Programmer Should Know About Memory," for the local-versus-remote latency model.
