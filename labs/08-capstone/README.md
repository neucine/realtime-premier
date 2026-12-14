# Lab 8: Capstone

The capstone is a design and evidence exercise, not a hidden solution. Use the 1 kHz controller or a workload of your own. Produce a working path, a measurement under load, a trace of the worst case, and a decision record.

The lab supports [Lesson 6.3](../../course/06-proof-and-operation/03-write-the-decision.md).

## What to build

Start with the simplest correct pipeline:

1. a generator that produces samples on a fixed schedule;
2. a bounded queue with an explicit overload policy;
3. a consumer that does a small amount of work per sample;
4. a timestamp at the intended arrival and at the actuator output;
5. a correctness check that every accepted sample is processed exactly once.

Then run it in three configurations:

- nominal: producer and consumer faster than the deadline;
- burst: a short burst that the queue can absorb;
- overload: a consumer slower than the producer for a sustained period.

## Use the model first

The [pipeline model](pipeline_model.py) lets you choose a capacity and policy before running the real code:

```sh
python3 labs/08-capstone/pipeline_model.py --capacity 64 --policy drop-oldest
python3 labs/08-capstone/pipeline_model.py --capacity 8 --policy latest
python3 labs/08-capstone/pipeline_model.py --capacity 256 --policy drop-newest
```

The model is not evidence about your machine. Use it to find the scenarios worth testing, then measure the real implementation.

## Required evidence

- machine, CPU topology, memory, devices, kernel, compiler, and flags;
- generator schedule and burst profile;
- raw latency samples or a histogram;
- p50, p99, p99.9, p99.99, maximum, and the sample count;
- misses and drops, with the policy that produced them;
- a trace of the worst sample;
- the latency budget with measured, modeled, and unknown terms;
- a failure policy for a missed deadline;
- a regression check.

## Decision record

Fill in [DECISION_RECORD.md](DECISION_RECORD.md). Keep it short enough to read in one sitting and specific enough that another engineer can challenge it.

## What "done" looks like

Done does not mean "no misses in one run." Done means:

- the result is correct;
- the measurement boundary matches the requirement;
- the load includes the conditions that matter;
- the tail is explained or explicitly marked unknown;
- the cost and failure policy are written down;
- a future change can be evaluated against the same record.
