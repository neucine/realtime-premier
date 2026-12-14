# Unit 5: The operating system

**Problem carried in:** Unit 4 shortened the I/O path. The control thread still shares a machine with the scheduler, the timer tick, device interrupts, power management, and other processes. A background log rotation, a network interrupt, or a scheduler decision can take the core away for longer than the remaining budget. The program is correct and the data is close; the operating system is the remaining source of jitter.

This unit partitions the machine. It gives ordinary work and interrupts a place to run, and gives the control thread a core with fewer reasons to be interrupted. Then it asks whether a real-time kernel is the right tool and how to prove that the configuration did what it claims.

## Why the lessons appear in this order

1. [Scheduling and priorities](01-scheduling-and-priorities.md) explains what a priority means, how a runnable thread becomes a running thread, and why a higher priority does not guarantee a bounded wake-up. It introduces `SCHED_FIFO`, deadline scheduling, priority inversion, and RT throttling.
2. [Isolate the hot path](02-isolate-the-hot-path.md) moves from policy to placement. It covers `isolcpus`, `nohz_full`, `rcu_nocbs`, IRQ affinity, C-states, SMT, cpuset partitions, and the checks that show what actually happened. Run the [isolation checklist](../../labs/07-isolation/README.md).
3. [Choose the kernel and prove it](03-choose-the-kernel-and-prove-it.md) compares `PREEMPT_RT` with a throughput kernel plus isolation. It covers the kernel command line, RT throttling, `cyclictest`, `oslat`, and the limits of a virtual machine. It ends with the evidence Unit 6 will use.

**Checkpoint:** Produce an isolation checklist with observed values, not just a copied kernel command line. Explain which interrupts, kernel threads, and power states can still run on the hot core, and what measurement supports your claim.

**Question handed to Unit 6:** The configuration is plausible. But plausible is not proof. How do we measure the tail under realistic load, trace the worst case, and decide whether the system is ready to operate?
