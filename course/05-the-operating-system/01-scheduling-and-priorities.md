# 5.1 Scheduling and priorities

**Question:** The control thread runs at the highest priority. Why can it still wait?

A priority is a preference, not a guarantee. It tells the scheduler which runnable thread to choose when several are ready. It does not remove interrupts, it does not make the kernel preemptible, and it does not stop a higher-priority mechanism from delaying the thread. Understanding the gap between "highest priority" and "bounded wake-up" is the point of this lesson.

## Runnable, running, and waiting

A thread is **running** when it is executing on a CPU. It is **runnable** when it could run but is waiting for a CPU. It is **blocked** when it is waiting for an event, such as data, a lock, or a timer. Scheduling latency is the time between becoming runnable and actually running.

On Linux, the scheduler has several policies:

- `SCHED_OTHER` (normal, CFS/EEVDF depending on kernel version) for ordinary work;
- `SCHED_BATCH` and `SCHED_IDLE` for low-priority background work;
- `SCHED_FIFO` and `SCHED_RR` for fixed-priority real-time threads;
- `SCHED_DEADLINE` for tasks with a runtime, deadline, and period.

`SCHED_FIFO` runs until it blocks or yields; a higher-priority `SCHED_FIFO` thread preempts it. `SCHED_RR` adds a time slice among equal-priority threads. `SCHED_DEADLINE` uses admission control and a bandwidth reservation, which can be a better fit for periodic work if the parameters are known.

## Higher priority does not mean bounded latency

Suppose the control thread is `SCHED_FIFO` priority 90. A network interrupt arrives on the same core while the thread is running. The CPU enters the interrupt handler, then the softirq, before returning to the thread. The thread was never preempted by a higher-priority *thread*, but it still lost time.

Other sources of delay:

- a non-preemptible kernel section;
- a timer tick or RCU callback;
- a page fault or TLB shootdown;
- a hypervisor preemption in a virtual machine;
- power-management wake-up from a deep C-state;
- a higher-priority interrupt thread.

The priority ordering applies to threads, not to every mechanism in the system. A real-time priority is one part of a larger configuration.

## Priority inversion, again

The lock example from Unit 3 is a scheduling problem. A high-priority thread waits for a low-priority lock holder while a medium-priority thread runs. Priority inheritance can bound the wait by temporarily raising the holder's priority. `SCHED_DEADLINE` and priority ceiling protocols address related problems, but none of them makes a shared resource free.

If the control thread must not block, the strongest design is to remove the blocking resource from its path: a lock-free handoff, a preallocated buffer, a bounded queue with an explicit overload policy. Priority alone cannot fix a design that requires waiting.

## RT throttling

Linux reserves a fraction of CPU time for non-real-time tasks by default, controlled by `/proc/sys/kernel/sched_rt_runtime_us` and `sched_rt_period_us`. If real-time threads consume the entire period, the kernel throttles them to prevent a runaway real-time task from locking up the machine.

For a dedicated control core, the default throttling may be irrelevant because the thread uses a small fraction of the period. For a busy polling design, it can cause an unexpected pause. Understand the setting before changing it. Disabling throttling removes a safety net; it does not create capacity.

## Affinity is part of the policy

`taskset` or `pthread_setaffinity_np` restricts a thread to a set of CPUs. Affinity reduces migration, which helps cache locality and makes the measurement easier to interpret. It does not isolate the core from interrupts or other kernel work. That is the next lesson.

Measure the effect of affinity separately from the effect of isolation. If you change both at once, you cannot tell which one reduced the tail. Run one change at a time, with the same workload and the same measurement boundary.

## A worked delay

The control thread wakes every 1,000 µs. It is `SCHED_FIFO` priority 90 on core 3. A network interrupt is also routed to core 3. During one period, the interrupt handler and softirq take 180 µs, then the scheduler runs a kernel thread for 40 µs before returning to the control thread. The thread's own work is 500 µs. The total is 720 µs, still inside the deadline. Add a 200 µs page fault and the total is 920 µs. Add a 100 µs queueing delay and the deadline is missed.

The priority did not prevent any of those delays. The fix is a combination: move the interrupt, pre-fault the page, and bound the queue. The priority only ensures that, once the thread is runnable, it is chosen ahead of ordinary work.

## Apply it to the controller

Start with a simple policy:

- run the control thread as `SCHED_FIFO` with a priority above ordinary work;
- pin it to one isolated core;
- keep the thread's own critical sections short and free of blocking calls;
- measure wake-up latency before and after each change;
- do not disable RT throttling unless the design requires it and the risk is understood.

If the thread must call into a driver or wait for I/O, consider `SCHED_DEADLINE` or a real-time kernel. If it never enters the kernel on the hot path, a throughput kernel with strict isolation may be the better fit.

## Check your understanding

1. What does a higher `SCHED_FIFO` priority guarantee?
2. Why can an interrupt delay a highest-priority thread?
3. What is RT throttling for?

**Answers:** (1) It is chosen ahead of lower-priority runnable threads; it does not eliminate interrupts, kernel work, or blocking. (2) Interrupt handling runs outside the thread priority order and can occupy the core. (3) It prevents a runaway real-time task from consuming all CPU time and locking out the rest of the system.

## Sources

- [Linux `sched(7)`](https://man7.org/linux/man-pages/man7/sched.7.html) for policies, priorities, and RT throttling.
- [Linux scheduler documentation](https://docs.kernel.org/scheduler/) for the current implementation.
- Jane W. S. Liu, *Real-Time Systems*, for priority inversion and scheduling assumptions.
- [Linux `taskset(1)`](https://man7.org/linux/man-pages/man1/taskset.1.html) for affinity.
