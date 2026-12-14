# Lab 6: Tail latency and coordinated omission

This lab is a model of a service with a rare stall. It compares an open-loop client, which sends on a fixed schedule, with a closed-loop client, which sends only after the previous response. Both use the same service times.

The lab supports [Lesson 1.3](../../course/01-deadline-and-latency/03-measure-the-tail.md) and [Lesson 6.1](../../course/06-proof-and-operation/01-measure-under-load.md).

## Run

```sh
python3 labs/06-tail-latency/tail_latency.py
```

The default run sends 100,000 requests at one per millisecond. Every 5,000th request takes an extra 20 ms.

## Predict first

- Which mode should show the stall in its maximum?
- Which mode should show it in p99.9?
- Which mode completes more requests in the same wall-clock time?
- What happens to the open-loop backlog after the stall?

## Interpret

The closed-loop p99.9 can look near the normal service time even though a 20 ms stall exists. The client was blocked during the stall and did not send, so the stall did not appear as a latency sample. The open-loop client kept its intended schedule, accumulated a backlog, and recorded the delay.

This is a model. It does not measure a real scheduler, network, or disk. Use it to understand the measurement error, then run the wake-up lab and your application under a realistic load.

## Extend

- Change `--stall-every` from 5000 to 500. Does the closed-loop p99.9 start to see the stall?
- Increase `--samples` until the rare event is represented. How many samples do you need?
- Add a service-time distribution instead of a fixed time. Does the closed-loop result still hide the stall?
- Add a queue with a finite capacity and an overload policy. Compare loss and latency.

The capstone model in [Lab 8](../08-capstone/README.md) extends these ideas with a bounded queue and drop policies.
