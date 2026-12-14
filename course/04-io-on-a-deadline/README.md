# Unit 4: I/O on a deadline

**Problem carried in:** Unit 3 made the in-process handoff predictable. But the sample does not appear in the ring by itself. It arrives through a socket, a device, or a file, and that path crosses the user-kernel boundary. A syscall, an interrupt, a copy, and a wake-up can consume more than the remaining budget before the ring is involved.

This unit prices that boundary, then reduces the number of times the program pays for it. It ends with the decision to bypass the kernel entirely, which is a bigger change than a tuning flag.

## Why the lessons appear in this order

1. [The price of a syscall](01-the-price-of-a-syscall.md) follows one `read` or `recv` from user space to the device and back. It separates transition, validation, copying, interrupt, and wake-up costs, and shows when batching changes the economics. The [I/O path diagram](../../diagrams/io-path.svg) is introduced here.
2. [io_uring and registered buffers](02-io-uring-and-registered-buffers.md) replaces one syscall per operation with shared submission and completion rings. It covers registered buffers, batching, polling, and the complexity that comes with them. Run the [io_uring lab](../../labs/05-io-uring/README.md) on Linux.
3. [When to bypass the kernel](03-when-to-bypass-the-kernel.md) compares AF_XDP, DPDK, SPDK, and RDMA. It gives a decision table and a worked case where bypass is rejected because the operational cost is larger than the latency gain.

**Checkpoint:** Compare a synchronous copy with a batched ring submission using the same bytes and a correctness check. State when the added complexity pays for itself, and name one condition under which you would not use it.

**Question handed to Unit 5:** The I/O path is shorter, but the operating system can still preempt the thread, migrate it, or deliver an interrupt on the wrong core. How do we make the core itself more predictable?
