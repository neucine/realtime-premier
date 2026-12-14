# 6.2 Trace the worst case

**Question:** The p99.99 is 1.4 ms. Which event caused the slowest samples, and how do we know?

A latency distribution tells you that the system is late. It does not tell you why. The next step is to take a small number of slow samples and reconstruct what happened around them. Tracing is the tool for that reconstruction. The goal is not to collect every event; it is to answer one question with the least data that can distinguish the candidate causes.

## Start from a timestamp

Record a timestamp at the beginning and end of the critical path. When a sample exceeds the threshold, save:

- the sample identifier and intended deadline;
- the start and end timestamps;
- the CPU and thread that ran each stage;
- the queue occupancy and drop counters;
- any application-level state that changed.

Then correlate that timestamp with kernel events. Without a common clock, the correlation is guesswork. `CLOCK_MONOTONIC` is consistent across threads on one machine; tracepoints use the same clock domain. For cross-machine correlation, use a synchronized clock and account for its error.

## The tools and what they answer

**`perf stat`** answers "how many?" It counts cycles, instructions, cache misses, TLB misses, context switches, and migrations. Use it to test a hypothesis, not to find an unknown cause.

**`perf record` / `perf report`** answers "where is the CPU time?" It samples the call stack and shows hot functions. It is less useful for a thread that is asleep or waiting; it sees only the time on CPU.

**`perf sched`** answers "when did the thread run, and what ran instead?" It records scheduler events and can show wake-up latency and migrations.

**`bpftrace`** answers "how often and how long?" It attaches to tracepoints and kprobes and can measure the time between two events, such as a wake-up and the next run, or a syscall entry and exit.

**ftrace / tracefs** answers "what is the exact sequence?" It records kernel events with low overhead and is useful for a short, focused window.

**Off-CPU analysis** answers "why was the thread not running?" It samples stacks when the thread is blocked, showing whether it waited on a lock, I/O, or the scheduler.

## A trace plan for the controller

Suppose the slow samples cluster around 1.4 ms. The budget says the likely terms are scheduler delay, page fault, and queueing. A focused plan:

1. Count `sched_switch` events on the hot core during the run, grouped by process. If anything other than the worker runs there, investigate.
2. Measure the time from the timer wake-up to the first user-space instruction. `bpftrace` can attach to the timer and scheduler tracepoints.
3. Count minor and major page faults for the process during the slow window. If a fault coincides with the tail, check whether the hot path allocated or touched a new page.
4. Record queue occupancy at the start and end of each sample. If the queue is full or growing, the delay is in the consumer, not the scheduler.
5. Check `/proc/interrupts` before and after. If an interrupt count jumps on the hot core, the interrupt routing is part of the story.

Run each trace for a short window around the slow event, not for the entire day. Keep the raw trace and the exact command. A trace with no timestamp and no workload context is not evidence.

## Avoid tracing-induced lies

Tracing adds overhead. A `bpftrace` script that fires on every memory access can change the timing so much that the original problem disappears or a new one appears. Use:

- a narrow filter, such as one PID or one CPU;
- a short duration;
- counts and histograms instead of per-event logging where possible;
- a comparison run with tracing off.

If the tail disappears when tracing is enabled, the trace is too invasive or the problem is sensitive to the added work. Say so; do not present the traced run as the production behavior.

## From symptom to cause

A slow sample is not explained by "the scheduler." The causal chain might be:

> A network interrupt on the hot core woke a softirq, which ran a kernel thread, which delayed the control thread's wake-up by 170 µs; the thread then touched a page that had been evicted, adding 190 µs; the queue had nine items, adding 250 µs.

Each link has a measurement. The fix follows the link that is both large and controllable:

- move the interrupt;
- pre-fault the page;
- bound the queue or change the overload policy.

If the trace cannot distinguish these links, the next experiment is to remove one candidate and see whether the tail changes. A trace is not a substitute for a controlled change.

## Apply it to the controller

Run the load test from Lesson 6.1 and save the ten slowest samples. Trace one of them with `perf sched` and one with a focused `bpftrace` script. Compare the two views. Does the thread wait for the CPU, or does it run and stall on memory? The answer determines whether Unit 5's isolation or Unit 2's memory work is the next lever.

## Check your understanding

1. Why is `perf record` weak for a sleeping thread?
2. What does an off-CPU trace show?
3. Why can tracing change the result?

**Answers:** (1) It samples only while the thread is on CPU, so it misses time spent blocked or waiting to run. (2) Why and for how long the thread was not running, including the stack that blocked it. (3) The tracing instrumentation adds work and can perturb scheduling, caches, and I/O.

## Sources

- Brendan Gregg, *Systems Performance* and *BPF Performance Tools*, for the tracing method and tool selection.
- [Linux `perf` documentation](https://perf.wiki.kernel.org/) for `perf sched`, `perf stat`, and `perf record`.
- [bpftrace documentation](https://bpftrace.org/) for tracepoint and kprobe syntax.
- [Linux ftrace documentation](https://docs.kernel.org/trace/) for tracefs and event tracing.
