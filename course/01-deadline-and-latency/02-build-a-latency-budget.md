# 1.2 Build a latency budget

**Question:** The deadline is 1,000 µs. Which part of the path is allowed to use it?

A deadline is not a target for one function. It is a shared resource. The sensor interface, the wake-up path, the parser, the filter, the control law, the output queue, and the actuator each consume part of it. If nobody assigns those parts, every stage can be locally "fast" while the sum is late.

A **latency budget** is a subtraction. Start with the deadline, subtract a reserve for the events you cannot schedule away, and divide the rest among stages. The budget is not a guarantee. It is a diagnostic checklist that tells you where to look when the measured distribution crosses the line.

## Start from the deadline, not from the code

Write the requirement first:

> Each sensor sample must be read, filtered, processed, and published to the actuator within 1,000 µs of the sample becoming available, for at least 99.999% of samples over a one-hour run.

Then draw the path and label the boundaries. A sample becomes available at the sensor interface. The program may observe it through an interrupt, a polled queue, a memory-mapped register, or a kernel socket. The output may be a register write, a shared-memory slot, a syscall, or a network packet. Each boundary has a cost and an uncertainty.

A first budget for the controller might look like this:

| Stage | Nominal | Tail allowance | Evidence |
| --- | ---: | ---: | --- |
| Sensor interrupt or poll detection | 30 µs | 80 µs | measured |
| Wake-up and scheduling | 50 µs | 250 µs | measured, weak |
| Read and parse sample | 40 µs | 70 µs | measured |
| Filter | 120 µs | 150 µs | measured |
| Control law | 80 µs | 100 µs | measured |
| Publish to actuator | 60 µs | 100 µs | modeled |
| Queueing and burst absorption | 0 µs | 150 µs | modeled |
| **Total** | **380 µs** | **900 µs** | |
| Reserve | | **100 µs** | unallocated |

The nominal total is 380 µs. The tail allowances sum to 900 µs, leaving 100 µs of reserve. Those numbers are not measurements; they are a plan for what to measure. The table is useful because each row has an owner and a test.

![A stacked latency budget showing the nominal path, the reserve, and the observed tail that pushes the total past the deadline.](../../diagrams/deadline-budget.svg)

*Figure 1. A budget becomes useful when the nominal path, the tail allowance, and the reserve are shown separately. In this example the observed tail adds 610 µs and the total reaches 1,150 µs.*

## Put the reserve in the plan

A budget with no reserve assumes every stage hits its allowance at the same time. Real systems rarely cooperate. A page fault during the filter, an interrupt during the control law, and a full output queue can coincide. The reserve is the space that lets the system absorb one unexpected event without missing the deadline.

How large should the reserve be? There is no universal number. Start from the observed tail and the cost of a miss. If the tail has a hard boundary that you can explain and test, a smaller reserve may be defensible. If the tail has never been fully explained, a larger reserve buys time to investigate. Do not hide the reserve inside a stage's estimate; make it visible.

The reserve also gives you a way to say no. If a new feature needs 150 µs and the reserve is 100 µs, the feature does not fit without removing something else or changing the deadline. That conversation is much clearer than "it feels slower."

## Percentiles are not additive

You cannot add the 99th percentile of each stage and get the 99th percentile of the total. The slow events may happen in different samples, or they may cluster. The sum of stage maxima is an upper bound only if every stage is simultaneously at its maximum, which is usually too pessimistic. The sum of stage medians is not the total median unless the stages are independent and similarly distributed.

Use the budget to allocate and to find leads, then measure the end-to-end distribution. If the total tail is much worse than the stage tails suggest, the missing time is in queueing, handoff, or correlation between stages. That is a useful finding, not a failure of the method.

## Utilization is not a deadline margin

Suppose the control task uses 400 µs of CPU per 1,000 µs period. Its utilization is 0.4. A common mistake is to conclude that there is 600 µs of margin. That is only true if the task always starts on time and never waits.

The waiting time depends on what else runs on the core, how interrupts arrive, and how the scheduler is configured. A background process that runs for 300 µs every 2 ms can overlap the control task's window even though the long-run CPU utilization is low. A burst of network packets can fill a queue while the average packet rate is modest. The budget should include a term for *interference*, not only for the task's own work.

For a periodic task, a simple feasibility check is to compare the total worst-case execution time of all tasks that can run on the core with the period. If the sum exceeds the period, no scheduling policy can guarantee every deadline. If the sum is below the period, feasibility depends on priorities, blocking, and interrupt behavior. The utilization bound is a starting point, not a proof.

## A worked tail

Return to the 1,150 µs observation. The nominal path used 540 µs, not 380 µs, because the real filter and control law were slower than the first estimate. The reserve was 460 µs. The tail added 610 µs:

- 170 µs of scheduler delay after a wake-up;
- 190 µs of page-fault handling;
- 250 µs of queueing behind a burst.

The sum is 1,150 µs, 150 µs past the deadline. The budget does not tell us how to remove those costs yet, but it tells us where to look. Unit 2 attacks the page fault. Unit 3 attacks the queue and the wake-up. Unit 5 attacks the scheduler delay.

This is how the course uses the budget: not as a prediction that survives contact with the machine, but as a map from a missed deadline to the next experiment.

## Build one for your system

1. Write the deadline and the success rate.
2. Draw the path from the triggering event to the observable result.
3. Mark every boundary: interrupt, syscall, queue, lock, device, network.
4. Assign a nominal cost and a tail allowance to each stage.
5. Mark which numbers are measured, modeled, or guessed.
6. Add a reserve and state what it is for.
7. Measure end-to-end and compare the result with the budget.

If a row has no evidence, that is the most important row in the table. A budget is not stronger than its weakest measurement.

## Practice

Use the [latency-budget lab](../../labs/01-latency-budget/README.md) to measure a periodic wake-up. Record the requested period, the number of samples, the observed median, the 99th percentile, and the maximum. Then add a synthetic stage that touches a large newly allocated buffer on every iteration. Predict which budget row will grow before you run it. Does the mean grow, the tail, or both?

Write the result as a table with "measured," "modeled," and "unknown" labels. Do not fill an unknown with a plausible number and call it measured.

## Check your understanding

1. Why is it wrong to add the 99th percentile of every stage to get the 99th percentile of the total?
2. What is the reserve for?
3. Why is low average CPU utilization not a latency guarantee?

**Answers:** (1) Slow events may occur in different samples or cluster; percentiles do not add linearly. (2) It absorbs unexpected events and makes the cost of a new feature visible. (3) Waiting depends on interference and bursts, not only on long-run average work.

## Sources

- Giorgio Buttazzo, *Hard Real-Time Computing Systems*, for periodic-task utilization and feasibility reasoning.
- Jane W. S. Liu, *Real-Time Systems*, for deadline-driven budgeting and scheduling assumptions.
- [Linux `sched(7)`](https://man7.org/linux/man-pages/man7/sched.7.html) for the scheduler policies referenced in the example.
- The [Compute Premier performance-reasoning unit](https://github.com/neucine/compute-premier) for the discipline of separating measured, modeled, and assumed numbers.
