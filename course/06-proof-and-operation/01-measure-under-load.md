# 6.1 Measure under load

**Question:** The idle system meets the deadline. Why does it miss during the production burst?

An idle benchmark measures the system with most of its interference removed. It can tell you that the code path is short and the caches are warm. It cannot tell you what happens when the network card delivers a burst, a log rotation starts, or another tenant competes for memory bandwidth. The deadline is a statement about the loaded system, so the test must include the load.

## Open loop and closed loop

A **closed-loop** test sends the next request only after the previous response. It is easy to write and it can hide overload: when the system stalls, the client stops sending, so the stall does not appear as a long queue of late requests. This is the coordinated omission problem from Unit 1, now at the workload level.

An **open-loop** test sends requests on a fixed schedule, independent of responses. If the system falls behind, the backlog and the latency grow visibly. The generator may need its own thread or machine so that its scheduling does not become the bottleneck.

For a control loop, the arrival process is already open: the sensor produces a sample every period whether or not the previous output is ready. Model the test the same way. Record latency from the intended sample time, not from the time the consumer got around to reading it.

## Include bursts and rare events

Production is not a uniform Poisson stream. It has bursts, periodic jobs, and rare events:

- a network microburst that delivers ten samples in one millisecond;
- a log rotation that writes a large file;
- a backup that scans the disk;
- a metrics scrape that allocates and formats strings;
- a firmware or thermal event that steals time below the OS;
- a code path that runs once an hour and touches cold memory.

Build a load profile with a steady rate and a burst rate. Run long enough to include the periodic events. If a one-hour run is too expensive, use a shorter run and state that the rare event was not exercised. Do not claim a one-hour guarantee from a one-minute test.

## Measure the distribution and the misses

Keep:

- the full histogram or raw samples;
- the count and duration of misses;
- the time of each miss and what else was running;
- the generator's intended schedule and actual send times;
- the machine and kernel configuration;
- the number of samples and the observation window.

Report p50, p99, p99.9, p99.99, and the maximum, with the sample count beside each. If the requirement is "no miss in an hour," the miss count is the primary result, not a percentile.

![The evidence loop: predict, run one change, check correctness, measure the tail, explain the gap, then revise or decide.](../../diagrams/evidence-loop.svg)

*Figure 1. A load test is one turn of the loop. Change one factor, keep the workload and boundary fixed, and explain the gap before changing another factor.*

## Sample size and run length

A percentile is an estimate from a finite sample. If 1% of samples are late and you run 100 samples, you expect one late sample; the estimate is almost meaningless. If the requirement is one miss per million, you need enough samples to see the event, or a model that bounds it.

For a 1 kHz loop:

- 10 seconds: 10,000 samples;
- 1 minute: 60,000 samples;
- 1 hour: 3.6 million samples;
- 24 hours: 86.4 million samples.

At 99.99% success, a one-minute run allows about six misses. At 99.9999%, it allows 0.06 misses, so a one-minute run may see none even if the system is not ready. The run length must match the claim.

## A regression check

A benchmark that lives only in a notebook does not protect the system. Add a check that runs on every change and fails when the tail regresses beyond a threshold. The check should:

- use a fixed workload and a fixed machine profile;
- record the distribution, not only a mean;
- compare against a stored baseline with a tolerance for noise;
- fail loudly when the sample count is too low to support the comparison;
- keep the raw output for investigation.

The threshold is a policy decision. A 10% regression in p99.9 may be noise on one machine and a real problem on another. Start with a generous threshold, then tighten it as the measurement stabilizes. Do not let a flaky test train the team to ignore failures.

## What a demonstration does not prove

A demonstration shows that the system can meet the deadline under one set of conditions. It does not prove that it will meet it under all conditions. The difference is the evidence:

- a demonstration has one run, one workload, and a happy path;
- an experiment has a prediction, a controlled change, a correctness check, and a distribution;
- an operating record has a machine profile, a load profile, raw data, and a stated limit.

The course asks for the third. It is more work, but it is the only kind of evidence that survives a production incident.

## Apply it to the controller

Build a generator that produces one sample per millisecond, with a burst of ten samples every 30 seconds. Run the controller for at least ten minutes. Record the latency from the intended sample time, the number of missed deadlines, and the queue occupancy. Then add a background load that mimics logging and metrics. Compare the distributions.

If the tail grows, do not immediately change the code. Use the trace lesson to find which event coincides with the slow samples. The load test tells you that there is a problem; the trace tells you where.

## Check your understanding

1. Why can a closed-loop test hide overload?
2. Why does a one-minute run not support a one-hour guarantee?
3. What should a regression check compare?

**Answers:** (1) The client stops sending during a stall, so the slow period is under-represented. (2) The rare events that cause misses may not occur in one minute; the sample count is too small for the claimed rate. (3) A distribution from a fixed workload and machine profile, against a stored baseline with a noise tolerance.

## Sources

- Gil Tene, "How NOT to Measure Latency," for coordinated omission and open-loop measurement.
- Brendan Gregg, *Systems Performance*, for workload characterization and experimental method.
- [Linux `perf`](https://perf.wiki.kernel.org/) and [`bpftrace`](https://bpftrace.org/) for collecting evidence during the run.
- The [Compute Premier](https://github.com/neucine/compute-premier) lab method for predict–measure–explain discipline.
