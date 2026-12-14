# Lab 1: Latency budget and wake-up jitter

This lab measures the gap between a requested periodic wake-up and the time the thread actually resumes. It is the first measurement in [Lesson 1.2](../../course/01-deadline-and-latency/02-build-a-latency-budget.md) and [Lesson 1.3](../../course/01-deadline-and-latency/03-measure-the-tail.md).

The timer requests a 1,000 µs period. The program records how late each wake-up is, then prints the mean, percentiles, maximum, and a histogram. It warms up for 100 wake-ups before recording. The clock boundary is the requested deadline to the first observation after `nanosleep` returns.

## Build and run

From the repository root:

```sh
make labs/01-latency-budget/jitter
./labs/01-latency-budget/jitter --samples 20000 --period-us 1000
```

On Linux, try pinning and locking memory:

```sh
./labs/01-latency-budget/jitter --samples 20000 --period-us 1000 --pin 2 --lock
```

Use `--pin` with a CPU that exists on your machine. On macOS the flag prints a warning and does nothing.

## Predict first

Before running, write down:

- whether most samples should be close to the requested period or close to zero lateness;
- whether the mean or the p99.9 should be larger;
- what should happen when another CPU-heavy process runs;
- whether a 20,000-sample run is enough to estimate p99.99.

The last question has a precise answer: 0.01% of 20,000 is two samples. The p99.99 estimate is not stable at that sample count.

## Compare conditions

Run at least three times:

1. idle machine;
2. one CPU-heavy background process;
3. your normal desktop load, if you are not on a dedicated test machine.

Keep the raw output from each run. Do not compare only the means. Compare the p99, p99.9, maximum, and the count beyond the period.

## Interpret

The lab measures wake-up lateness, not end-to-end application latency. The delay includes timer resolution, scheduler wake-up, and whatever the process does after the sleep returns. It does not include the work before the sleep or the cost of the next stage.

A large maximum can come from a debugger, a background job, or a one-time startup effect. Repeat the run and see whether the value recurs. A tight cluster with a long sparse tail is evidence of occasional interference, not proof of a specific cause.

## Extend

- Change the period to 100 µs and 10,000 µs. Predict how the distribution changes.
- Add a synthetic 50 µs computation before the next sleep. Does the lateness distribution change?
- Add a large newly allocated buffer and touch one page per iteration. Predict which part of the distribution moves.
- Compare `nanosleep` with a busy-wait until the deadline. The busy-wait may reduce lateness but burns a core.

Keep the machine, compiler, flags, run length, and load in an [experiment note](../../experiments/TEMPLATE.md).
