# 6.3 Write the decision

**Question:** The system meets the deadline in the test. Should it ship?

That is an engineering and product decision, not only a performance result. The test is evidence; the decision adds cost, risk, operating assumptions, and the consequences of being wrong. A decision record makes those parts visible so that a future change can be evaluated against the same reasoning.

## What goes in the record

A useful record is short enough to read and specific enough to challenge:

1. **Decision:** what is being chosen, and what alternatives were rejected.
2. **Requirement:** the deadline, success rate, observation window, and consequence of a miss.
3. **Workload:** arrival pattern, burst profile, data size, and optional work.
4. **Environment:** machine, CPU topology, memory, devices, kernel, compiler, and libraries.
5. **Evidence:** the end-to-end distribution, miss count, trace of the worst case, and correctness check.
6. **Budget:** measured and modeled terms, plus the reserve.
7. **Cost:** hardware, engineering time, operating effort, power, and lost capacity.
8. **Risk:** what can invalidate the result, and how the system behaves when it does.
9. **Sensitivity:** which assumption, if changed, would reverse the decision.
10. **Reversal condition:** the measurement or event that would make the team reconsider.

The record is not a sales document. It should include the result that disagrees with the plan.

## Separate the kinds of claim

Use explicit labels:

- **Measured:** observed on the named machine with the named workload.
- **Documented:** stated by a standard, manual, or kernel document.
- **Modeled:** predicted from a formula with stated assumptions.
- **Unknown:** not measured; state what would be needed.

For example:

- "The p99.99 end-to-end latency was 840 µs on the test machine" is measured.
- "The ring is wait-free for each side under the stated capacity" is documented by the algorithm and the memory model, with assumptions.
- "The queue absorbs a ten-sample burst" is modeled from the service rate and buffer size.
- "The system will meet the deadline for every possible network pattern" is unknown and probably false.

Naming the kind of claim prevents a model from being repeated as a measurement.

## Include the failure policy

A hard deadline needs a plan for the case where the deadline is missed anyway:

- detect the miss;
- mark the output as stale or invalid;
- fall back to a safe state;
- log enough context to diagnose;
- alert the operator;
- avoid a cascade in the next stage.

The plan can be simple, but it must exist. "It won't happen" is not a failure policy. A system that silently commands an actuator from stale data is worse than one that reports a missed cycle.

## Cost and sensitivity

Latency work can consume capacity. Isolating two cores removes them from the general pool. Disabling SMT may halve the throughput of some workloads. Pinning memory and using huge pages can increase footprint. A dedicated polling core burns power even when idle.

The record should show the cost and the sensitivity:

- If the input rate doubles, does the design still meet the deadline?
- If the kernel is upgraded, which assumptions change?
- If the device moves to another NUMA node, what happens?
- If the burst lasts ten times longer, does the queue overflow?
- If the team cannot maintain the custom configuration, what is the fallback?

A decision that works only at the measured rate is a decision with a narrow operating envelope. Say so.

## Capstone checklist

For the 1 kHz controller, provide:

- a correct reference implementation and an input generator;
- a machine and software manifest;
- raw latency samples with warm-up and sample count;
- a latency budget with measured, modeled, and unknown terms;
- a burst test and an overload test;
- a trace of the worst observed case;
- an isolation checklist with observed values;
- a failure policy and a regression check;
- a decision record with cost, risk, and a reversal condition.

If a section is missing, the capstone is incomplete. The point is not to produce a perfect system; it is to know which parts are supported by evidence and which are not.

## A short example

> **Decision:** Use a single isolated core, a preallocated SPSC ring, and a polled sensor path for the 1 kHz controller. Reject DPDK for this version.
>
> **Requirement:** 99.999% of samples complete within 1,000 µs over a one-hour run; a miss commands a safe fallback and raises an alert.
>
> **Evidence:** 3.6 million samples; p99.99 = 840 µs; 2 misses in the run, both correlated with a log-rotation burst. The trace showed a page fault in the logging path, not the control path. The control path's maximum was 960 µs.
>
> **Cost:** one core removed from the general pool, 64 MB locked memory, and a custom isolation configuration.
>
> **Risk:** a kernel or firmware change may move interrupts back onto the hot core. A longer burst may fill the ring.
>
> **Reversal condition:** if the input rate exceeds 20,000 samples/s or the p99.99 exceeds 900 µs after a kernel upgrade, revisit the polling and I/O design.

Notice that the example includes a miss. A record that reports only success is not credible.

## Check your understanding

1. Why should a decision record include the alternatives that were rejected?
2. What is the difference between a modeled and a measured claim?
3. Why is a failure policy part of a real-time design?

**Answers:** (1) It shows the trade-offs and makes a future change easier to evaluate. (2) A measurement is observed on a named configuration; a model is a prediction with assumptions. (3) Because the deadline can still be missed; the system needs a defined, safe response.

## Sources

- [Architecture decision records](https://adr.github.io/) for the record format and the practice of capturing context.
- NASA/SP-2016-6105 Rev 2, *NASA Systems Engineering Handbook*, for the discipline of requirements, evidence, and risk, adapted here to a small software system.
- [Linux real-time documentation](https://docs.kernel.org/core-api/real-time/) for the operating assumptions that belong in the record.
- The [Compute Premier](https://github.com/neucine/compute-premier) capstone method for cost and sensitivity analysis.
