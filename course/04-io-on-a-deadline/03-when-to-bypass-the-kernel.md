# 4.3 When to bypass the kernel

**Question:** If the kernel path is too slow, why not remove the kernel from the data path entirely?

Full kernel bypass does exactly that. AF_XDP, DPDK, SPDK, and RDMA move packet or storage processing into user space or into the device, avoiding the kernel's networking or storage stack. The latency can be much lower and the throughput much higher. The cost is that your program now owns more of the system: device setup, memory management, polling, failure handling, and observability.

Bypass is not a free upgrade. It is a different architecture with a different operational surface. This lesson gives a decision procedure, not a ranking.

## The main options

| Technology | What it bypasses | How it works | Typical use |
| --- | --- | --- | --- |
| **AF_XDP** | Kernel network stack | An XDP program redirects frames to a user-space memory region (UMEM); the application reads and writes descriptor rings | Packet processing that still wants to coexist with Linux |
| **DPDK** | Kernel network stack and driver | The NIC is bound to a user-space poll-mode driver; the application owns the device queues | High-rate network appliances with dedicated cores |
| **SPDK** | Kernel storage stack | A user-space NVMe driver polls device queues directly | High-IOPS storage services |
| **RDMA** | Remote CPU and kernel stack | The NIC reads or writes remote memory directly, often with one-sided operations | Low-latency cluster communication |

AF_XDP is the gentlest of these because it can coexist with the kernel and does not require unbinding the NIC. DPDK and SPDK take exclusive ownership of a device. RDMA changes the network programming model and requires compatible hardware and fabric configuration.

## The decision table

Ask these questions in order:

1. **Is the kernel path actually the bottleneck?** Measure the time in syscall, copy, interrupt, and wake-up. If the tail is scheduling or memory, bypass will not fix it.
2. **Is the required rate beyond what a tuned kernel path can do?** A batched `io_uring` or `recvmmsg` path may be enough. Do not bypass to solve a problem that batching solves.
3. **Can the application own a core and a device?** Bypass usually requires polling, pinned memory, huge pages, and a dedicated core. If the machine is shared or the workload is bursty, the cost may be unacceptable.
4. **Can the team operate it?** A bypass path loses kernel tools, driver updates, and standard observability. The team must be able to debug a device queue, a memory registration, and a poll loop.
5. **Does the rest of the system benefit?** If only one stage is 20 µs faster but the end-to-end deadline is dominated by a 700 µs queue, the bypass is not the right first move.

If the answer to any of the first three is no, stop. If the answer to the last two is no, the operational risk may outweigh the latency gain.

## A worked rejection

The controller receives 1,000 samples per second. The measured tail is 1,150 µs:

- 170 µs scheduler delay;
- 190 µs page fault;
- 250 µs queueing;
- 540 µs nominal work.

The I/O path contributes about 70 µs. A DPDK rewrite might remove 50 µs of that, at the cost of a dedicated core, a bound NIC, huge pages, and a new failure mode. The same effort applied to the page fault and queueing could remove 440 µs. Bypass is rejected, not because it is bad technology, but because it attacks the wrong term in this budget.

Now change the workload: 500,000 packets per second, a 20 µs deadline, and a measured kernel path of 15 µs with high jitter. The I/O term dominates. AF_XDP or DPDK may be justified, provided the team can operate it and the rest of the pipeline can keep up.

## The costs that move rather than disappear

Bypass moves work into your program:

- **Memory:** huge pages, pinned buffers, DMA-safe allocations, and lifetime rules.
- **Polling:** a core that spins instead of sleeping, which changes power and capacity planning.
- **Device ownership:** binding and unbinding, driver versions, reset and recovery.
- **Observability:** fewer kernel counters, more custom metrics; `perf` and `bpftrace` may still help, but the device path is yours.
- **Security:** a user-space driver or packet path must validate input that the kernel used to validate.
- **Portability:** the code is tied to a device, a driver, and a kernel version.

These costs are not reasons to avoid bypass forever. They are reasons to choose it deliberately, with a test that shows the end-to-end benefit.

## Apply it to the controller

The controller's 1,000 samples per second do not justify full bypass. A batched receive path, a registered buffer, and a well-placed interrupt are likely enough. If the controller later moves to a 100 kHz sensor or a multi-gigabit packet stream, revisit the decision with a new budget.

The decision record should name:

- the measured kernel-path cost;
- the expected bypass gain;
- the cores, memory, and devices the bypass will consume;
- the failure and recovery plan;
- the observability plan;
- the condition that would make the team reverse the decision.

## Check your understanding

1. What does AF_XDP bypass, and how does it differ from DPDK?
2. Why can bypass make latency more predictable but operations less predictable?
3. What evidence would justify bypass?

**Answers:** (1) It bypasses the kernel network stack while coexisting with Linux; DPDK binds the NIC to a user-space driver and takes exclusive ownership. (2) The data path avoids kernel scheduling and interrupts, but the team now owns device setup, polling, and failure handling. (3) A measured kernel-path bottleneck that dominates the deadline, plus the capacity and operational ability to own the device path.

## Sources

- [AF_XDP documentation](https://docs.kernel.org/networking/af_xdp.html) for the UMEM and ring model.
- [DPDK programmer's guide](https://doc.dpdk.org/guides/prog_guide/) for poll-mode drivers and huge-page requirements.
- [SPDK documentation](https://spdk.io/doc/) for user-space NVMe.
- [RDMA verbs documentation](https://docs.kernel.org/infiniband/) for the kernel-side model; vendor documentation covers the device specifics.
- [`io_uring(7)`](https://man7.org/linux/man-pages/man7/io_uring.7.html) as the lower-complexity alternative to full bypass.
