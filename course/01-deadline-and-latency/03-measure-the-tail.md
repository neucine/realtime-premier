# 1.3 Measure the tail

**Question:** How can a benchmark report a healthy 99th percentile while users still see stalls?

The previous lesson produced a budget. This lesson asks whether the numbers used to fill it are trustworthy. Latency measurement has three common failure modes: the timing boundary is wrong, the sample is too small or too coarse, and the measurement itself misses the slow periods. Each one can make a failing system look healthy.

## Pick a clock and a boundary

Use a monotonic clock for intervals. Wall-clock time can jump when the system adjusts its time, which turns a 300 µs delay into a negative or enormous number. On Linux, `CLOCK_MONOTONIC` is the usual choice. For cross-machine timestamps, a synchronized clock such as PTP may be needed, but its synchronization error becomes part of the measurement.

State the boundary in both directions. If the timer starts when the application calls `read()` but the packet arrived 200 µs earlier in the kernel, the measured latency is not the network-to-application latency. If the timer stops when the application writes to a socket buffer but the NIC transmits later, the measured latency is not the application-to-wire latency. The boundary must match the requirement.

Also state what is included. Thread creation, warm-up, allocation, and logging can dominate a short run. A benchmark that excludes them may describe a steady state that production never reaches. A benchmark that includes them may describe startup rather than the hot path. Neither is wrong; hiding the choice is wrong.

## A histogram is the primary record

A mean and a percentile are summaries. Keep the histogram or the raw samples so that a later question can be answered without rerunning the test. A histogram with 1 µs bins can show a cluster at 200 µs and a separate cluster at 1.2 ms. A single p99 can hide the second cluster if fewer than 1% of samples fall there.

For a 1 kHz loop, a one-minute run has 60,000 samples. The 99.99th percentile is estimated from roughly six samples. That is not enough to characterize a rare event. A one-hour run has 3.6 million samples, and the 99.999th percentile is estimated from about 36 samples. Even then, the estimate is uncertain. Report the sample count beside every percentile and do not present a p99.999 from 1,000 samples as if it were measured.

The maximum is a single observation. It is useful for finding a case to investigate, but it is not a stable summary. Run long enough to see repeated tail events, or state that the maximum is an anecdote.

## Coordinated omission

Imagine a service that normally responds in 200 µs. During a 100 ms stall, the client is blocked waiting for a response, so it does not send new requests. When the stall ends, the client sends the next request and records a 200 µs latency. The 100 ms wait disappears from the latency samples because no request was measured during it.

This is **coordinated omission**: the measurement loop coordinates with the system's stalls and therefore omits them. It is common in closed-loop benchmarks where each request waits for the previous response. It makes a system look better precisely when it is overloaded.

The fix is to record latency against the *intended* schedule, not the actual send time. If a client intends to send one request every millisecond, the latency of request $i$ is measured from its intended send time, even if the previous response delayed the actual send. A scheduler that falls behind accumulates the delay instead of hiding it.

![The evidence loop: predict, run one change, check correctness, measure the tail, explain the gap, then revise or decide.](../../diagrams/evidence-loop.svg)

*Figure 1. Measurement is part of the design loop. A result is only useful when the prediction, the changed factor, the correctness check, and the raw distribution are kept together.*

## Warm-up, sample count, and run length

A short warm-up lets caches, page tables, thread pools, and device queues reach a steady state. It can also hide a real cold-start cost. Decide which state the requirement describes. A controller that starts once and runs for days should be measured after startup, but the startup path still needs its own test.

Run long enough to include the events that matter: periodic background jobs, log rotation, network bursts, thermal changes, and the scheduler's own behavior. If the requirement is "one hour without a miss," a ten-second benchmark cannot support it. If the requirement is "no miss during a 10 ms control cycle," a one-hour average is not the right measurement.

Repeat the run and report variability. A single run of a noisy system is not a distribution. Keep the machine state, the load generator, and the exact commands. If the result changes when the order of tests changes, the tests are interfering with each other.

## What the lab does

The [latency-budget lab](../../labs/01-latency-budget/README.md) implements a periodic wake-up loop. It records the difference between the intended deadline and the time the thread actually resumes. It reports a histogram and percentiles. The [tail-latency model lab](../../labs/06-tail-latency/README.md) simulates a service with a rare stall and compares a closed-loop measurement with an open-loop one. It is a model, not a hardware measurement, but it makes coordinated omission concrete.

When you run either lab, write down the prediction first. For the wake-up loop, predict that most samples cluster near the requested period and a few are much larger. For the tail model, predict that the closed-loop p99 is lower than the open-loop p99 during the stall. Then check whether the result matches.

## Interpret with care

A large maximum can come from a debugger, a live migration, a backup, or a thermal event. A small maximum can come from a test that never exercised the path that fails in production. Neither number is self-explanatory. Ask:

- What was the machine doing besides the test?
- Which cores ran the test and the load generator?
- Was the clock source the same for both ends?
- Did the test include the burst or only the steady state?
- Did the measurement loop omit samples during a stall?
- Is the percentile estimated from enough samples to be meaningful?

The goal is not to produce a reassuring graph. It is to find the conditions under which the deadline fails and to decide whether those conditions are inside the requirement.

## Practice

Run the wake-up lab for 10,000 samples on an idle machine, then under load. Keep both histograms. Compute the median, p99, p99.9, and maximum, and write the sample count next to each. Then run the tail model lab with and without coordinated omission and explain the difference in one paragraph.

Finally, take the budget from Lesson 1.2 and mark each row "measured," "modeled," or "unknown." Which row would you test next, and what would the test change about the design?

## Check your understanding

1. Why is `CLOCK_MONOTONIC` preferred for interval measurement?
2. What is coordinated omission?
3. Why should a percentile be reported with its sample count?

**Answers:** (1) It does not jump when wall-clock time is adjusted. (2) The measurement loop skips samples during a stall, so the slow period is under-represented. (3) A percentile estimated from a few samples is uncertain; the count shows how much evidence supports it.

## Sources

- Gil Tene, "How NOT to Measure Latency," for coordinated omission and the difference between a latency distribution and a summary.
- [Linux `clock_gettime(2)`](https://man7.org/linux/man-pages/man2/clock_gettime.2.html) for clock sources and monotonic time.
- Brendan Gregg, *Systems Performance*, for measurement boundaries, workload characterization, and the discipline of keeping raw data.
- [HdrHistogram](https://hdrhistogram.github.io/HdrHistogram/) for a practical high-dynamic-range histogram design; the course does not require the library.
