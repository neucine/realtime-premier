# Unit 1: The deadline, not the average

**Problem carried in:** A 1 kHz control loop reads a sensor, filters the sample, computes an output, and sends it to an actuator. The mean end-to-end time is 210 µs. The deadline is 1,000 µs. Yet about six cycles a minute arrive late. The operators have a graph that says "fast" and a machine that occasionally fails.

This unit changes the question. Instead of asking "how fast is it on average?", we ask "how often is it late, by how much, and which part of the path has no evidence?" That question produces a latency budget and a measurement plan. It does not yet remove the delay.

## Why the lessons appear in this order

1. [The deadline is not an average](01-the-deadline-not-an-average.md) starts with the misleading graph. It defines latency, jitter, deadlines, and tail percentiles, then shows why a rare event can dominate correctness. Run the [latency-budget lab](../../labs/01-latency-budget/README.md) after this lesson.
2. [Build a latency budget](02-build-a-latency-budget.md) turns the deadline into a subtraction. It assigns time to each stage, includes a reserve, and shows how queueing grows when utilization approaches one. A worked example uses the same 1 kHz loop.
3. [Measure the tail](03-measure-the-tail.md) asks whether the numbers can be trusted. It covers histograms, percentiles, sample counts, timing boundaries, and coordinated omission. The [tail-latency model lab](../../labs/06-tail-latency/README.md) makes the measurement error visible without special hardware.

**Checkpoint:** Given a deadline and a measured latency distribution, state whether the system meets it, which percentile is relevant, and which stage has the least evidence. Then explain one way the measurement itself could be hiding failures.

**Question handed to Unit 2:** The budget shows that memory stalls and page faults consume a large part of the tail. Why do they happen inside the loop, and how do we move that work out of the deadline?
