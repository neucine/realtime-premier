# Unit 6: Proof and operation

**Problem carried in:** Unit 5 produced a configuration that looks right: isolated cores, pinned threads, a real-time priority, and a measured wake-up latency below the budget. The team wants to ship it. But an idle benchmark is not production. A burst, a page fault, a firmware event, or a code change can reopen the tail. The configuration is a hypothesis; this unit turns it into evidence and an operating decision.

## Why the lessons appear in this order

1. [Measure under load](01-measure-under-load.md) replaces the idle benchmark with a realistic arrival pattern, bursts, and an open-loop measurement that does not omit stalls. It covers sample size, regression checks, and the difference between a demonstration and an experiment.
2. [Trace the worst case](02-trace-the-worst-case.md) takes the slowest sample and asks what happened. It uses `perf`, `bpftrace`, and kernel tracepoints to connect a latency symptom to a cause without drowning in data.
3. [Write the decision](03-write-the-decision.md) turns the evidence into a record: what was measured, what was assumed, what it costs, what can fail, and what would change the decision. It includes the capstone checklist and links to the [capstone lab](../../labs/08-capstone/README.md) and its [decision-record template](../../labs/08-capstone/DECISION_RECORD.md).

**Checkpoint:** Defend a design for the 1 kHz loop using an end-to-end distribution, a trace of the worst case, and a written account of what remains unknown. State the condition under which you would reverse the design.

**Question handed forward:** There is no next unit. The handoff is to operation: a new workload, a kernel update, or a failed assumption reopens the chain at the layer that changed.
