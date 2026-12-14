# 5.3 Choose the kernel and prove it

**Question:** Do we need a real-time kernel, or is a throughput kernel with isolation enough?

The answer depends on where the deadline-bound thread spends its time. If it never enters the kernel on the hot path, a throughput kernel with strict isolation can be the better choice. If it must call into drivers, use `SCHED_FIFO`, or wait on kernel services, a kernel with bounded preemption may be necessary.

This lesson compares the two paths and then asks for evidence. A kernel configuration is a hypothesis until a measurement supports it.

## Two architectures

**Throughput kernel plus isolation.** The kernel is optimized for throughput. The hot thread runs in user space, polls its devices or uses a bounded in-process handoff, and never blocks. Isolated cores keep interrupts and ordinary work away. This design can achieve very low jitter because the hot path does not depend on kernel preemption. It requires the application to own more of the I/O path and to handle the case where the kernel does intervene.

**`PREEMPT_RT`.** Most kernel code becomes preemptible, so a high-priority thread can interrupt kernel work sooner. This reduces worst-case scheduling latency for threads that must use kernel services. The cost is some throughput and a more complex kernel configuration. `PREEMPT_RT` has been merged into mainline Linux over time; check your kernel version and config rather than assuming a separate patch set.

Neither architecture is universally better. The right choice follows from the hot path's dependencies.

## A decision table

| Question | If yes | If no |
| --- | --- | --- |
| Does the hot thread call into the kernel every period? | `PREEMPT_RT` is a candidate | Isolation may be enough |
| Does it block on a driver, socket, or filesystem? | Bound the kernel path or move it off the hot thread | User-space polling may fit |
| Is the device interrupt on the hot core? | Move it or use a polled path | Keep the current routing |
| Is the machine virtualized? | Measure host preemption; a VM may not support hard guarantees | Bare metal is easier to reason about |
| Can the team maintain a custom kernel? | `PREEMPT_RT` is feasible | Prefer the distribution kernel |
| Is throughput secondary? | Real-time tuning is justified | Measure the cost before committing |

The table is a starting point. The measurements decide.

## RT throttling and safety

Linux reserves some CPU time for non-real-time work. If real-time threads consume the entire period, the kernel throttles them. The defaults are in:

```sh
cat /proc/sys/kernel/sched_rt_runtime_us
cat /proc/sys/kernel/sched_rt_period_us
```

For a control thread that uses a small fraction of each period, the default is usually fine. For a busy-polling design, the reservation may need to be understood or changed. Disabling throttling can lock out the rest of the system if the real-time thread spins forever. Treat it as a safety mechanism, not a performance knob.

## Measure wake-up latency

`cyclictest` is the standard tool for measuring timer wake-up latency. A typical run:

```sh
sudo cyclictest --mlockall --smp --priority=90 --interval=1000 --distance=0 --duration=60
```

The `Max` column is the worst observed wake-up delay. The histogram (`-h`) shows the distribution. Run it with the same affinity and isolation as the real worker. A run on an idle desktop with no isolation is not evidence about the controller.

`oslat` measures operating-system latency under load. It can expose delays that an idle `cyclictest` misses. Use both: one for the timer path, one for the system's response under work.

## The limits of the evidence

A `cyclictest` maximum is an observation, not a proof. It depends on:

- the kernel version and configuration;
- the number of cores and the topology;
- the firmware and BIOS settings;
- the devices and interrupts;
- the background load;
- the duration of the run;
- whether the machine is virtualized.

Run long enough to include the periodic events that matter. Keep the machine state and the raw histogram. If the maximum is much larger than the rest of the distribution, find the event before dismissing it as noise.

## Apply it to the controller

The controller can start with a distribution kernel and strict isolation. Measure the wake-up tail with `cyclictest` and the end-to-end tail with the application's own timer. If the tail is dominated by kernel entry or driver work, try `PREEMPT_RT` on a test machine. Compare the same workload and the same measurement boundary.

Do not switch kernels to fix a page fault or a queueing problem. Those are application-level issues. The kernel choice addresses a specific class of delay: non-preemptible kernel work on the hot path.

## Check your understanding

1. When is a throughput kernel plus isolation a good choice?
2. What does `PREEMPT_RT` change?
3. Why is a `cyclictest` maximum not a proof?

**Answers:** (1) When the hot thread stays in user space and does not depend on kernel preemption. (2) It makes most kernel code preemptible, reducing the worst-case time before a high-priority thread can run. (3) It is a finite observation on one configuration; firmware, devices, load, and duration can change the result.

## Sources

- [Linux real-time documentation](https://docs.kernel.org/core-api/real-time/) for `PREEMPT_RT` and latency tuning.
- [`cyclictest` and `rt-tests`](https://git.kernel.org/pub/scm/utils/rt-tests/rt-tests.git/) for wake-up latency measurement.
- `oslat` from the real-time test suite for operating-system latency under load.
- [Linux `sched(7)`](https://man7.org/linux/man-pages/man7/sched.7.html) for RT throttling parameters.
