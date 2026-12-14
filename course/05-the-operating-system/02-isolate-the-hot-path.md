# 5.2 Isolate the hot path

**Question:** The control thread has the right priority. How do we stop everything else from running on its core?

Priority controls which thread the scheduler chooses. Isolation controls which work is allowed to compete in the first place. A typical real-time machine is partitioned into two zones:

- **Housekeeping cores** run the operating system, SSH, logging, metrics, backups, and most device interrupts.
- **Isolated cores** are removed from general load balancing. Each runs one pinned, deadline-bound worker.

The partition is a set of agreements between the boot configuration, the scheduler, the interrupt controller, the power manager, and the application. Changing one without checking the others produces a configuration that looks right and behaves differently.

## The main controls

**`isolcpus=domain,managed_irq,2-7`** removes CPUs 2–7 from the general scheduler's domains and keeps managed interrupts away. Modern kernels also support cpuset v2 partitions (`cpuset.cpus.partition=isolated`), which can be a more flexible alternative. Check the kernel documentation for your version.

**`nohz_full=2-7`** stops the periodic scheduler tick on those CPUs when a single task is running. It reduces timer interrupts, but it requires care with RCU and other per-CPU work.

**`rcu_nocbs=2-7`** offloads RCU callbacks from the isolated CPUs to housekeeping CPUs. Without it, RCU work can still run on the isolated core.

**`irqaffinity=0-1`** routes managed device interrupts to the housekeeping cores. Some interrupts are not managed or are pinned by the driver; verify with `/proc/interrupts`.

**CPU idle state limits** (`processor.max_cstate=0`, `intel_idle.max_cstate=0`, or the platform equivalent) keep the core out of deep sleep states that take time to exit. This costs power. It is a latency decision, not a free optimization.

**`nosmt`** disables simultaneous multithreading so two logical threads do not share the execution units and caches of one physical core. It reduces capacity and may not be necessary if the sibling is also controlled. Measure both configurations.

**`transparent_hugepage=never`** avoids background compaction stalls. If huge pages are used, reserve them explicitly at boot and map them at startup.

![Housekeeping cores, isolated cores, interrupt routing, and memory locality on one machine.](../../diagrams/isolation-layout.svg)

*Figure 1. Isolation is a set of placement decisions. The boot parameters, the interrupt routing, the cpuset, and the application's affinity must agree. The diagram is a model; the actual topology and kernel version determine the commands.*

## The checks that matter

After boot, verify:

```sh
cat /proc/cmdline
cat /sys/devices/system/cpu/isolated
cat /sys/devices/system/cpu/nohz_full
cat /proc/interrupts
taskset -pc $$
```

Then check what is actually running on the hot core. `bpftrace` can count `sched_switch` events by CPU and process. `perf` can show migrations and interrupts. `/proc/<pid>/status` shows the allowed CPU mask. `numactl --hardware` shows the topology.

A configuration is not proven by the presence of a boot flag. It is proven by a trace that shows the hot core running only the intended worker during the measured window, plus a latency distribution that meets the requirement.

## What isolation does not remove

- **Unmanaged interrupts:** some devices use interrupts that are not steered by `irqaffinity`.
- **Kernel threads:** workqueues, timers, and RCU can still run unless offloaded.
- **Hypervisor preemption:** a virtual machine's vCPU can be descheduled by the host.
- **Firmware and management:** SMI, thermal events, and BIOS power management can steal time below the OS.
- **Application mistakes:** a page fault, allocation, or blocking call on the hot path remains a source of jitter.

Isolation reduces the number of reasons the core can be interrupted. It does not make the core a private, uninterruptible processor.

## A staged experiment

Do not change every parameter at once. A useful sequence:

1. Baseline: no isolation, measure the wake-up tail.
2. Pin the worker to one core, measure.
3. Isolate that core, reboot, measure.
4. Move managed interrupts to housekeeping, measure.
5. Disable deep C-states, measure.
6. Change SMT, measure.

At each step, keep the workload and the measurement boundary the same. If the tail improves, record which change is responsible. If it does not, you have learned that the parameter is not the bottleneck on this machine.

## Apply it to the controller

For a 1 kHz controller on an eight-core machine:

- cores 0–1: housekeeping, OS, interrupts, logging;
- cores 2–7: isolated, one control-related worker per core;
- the control thread pinned to core 2;
- the sensor interrupt steered to core 0 or 1, unless the driver requires a local interrupt and the device is on the same node;
- the control thread's buffers on the same NUMA node;
- deep C-states disabled if the wake-up tail requires it;
- SMT disabled only if the sibling thread causes measured interference.

Record the exact kernel version and command line. A different kernel may interpret the same flags differently.

## The checklist lab

The [isolation checklist](../../labs/07-isolation/README.md) prints the boot command line, isolated and tickless CPUs, huge-page state, and interrupt counts. It is a starting point, not a proof. Add a trace of `sched_switch` on the hot core and a `cyclictest` run with the worker's priority and affinity.

## Check your understanding

1. What is the difference between a high-priority thread and an isolated core?
2. Why can `nohz_full` require `rcu_nocbs`?
3. Why is a boot flag not proof of isolation?

**Answers:** (1) Priority affects scheduling choices; isolation removes the core from general scheduling and steers interrupts away. (2) RCU callbacks and per-CPU work can still run on the core; offloading them keeps the tickless core quiet. (3) The kernel, firmware, drivers, and workload may still place work on the core; a trace is needed.

## Sources

- [Linux kernel command-line parameters](https://docs.kernel.org/admin-guide/kernel-parameters.html) for `isolcpus`, `nohz_full`, `rcu_nocbs`, and related options.
- [Linux cgroup v2 cpuset documentation](https://docs.kernel.org/admin-guide/cgroup-v2.html) for isolated partitions.
- [Linux real-time documentation](https://docs.kernel.org/core-api/real-time/) for real-time configuration and diagnostics.
- [Linux `perf`](https://perf.wiki.kernel.org/) and [`bpftrace`](https://bpftrace.org/) for verifying what runs on a core.
