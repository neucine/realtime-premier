# 3.3 When the consumer falls behind

**Question:** The queue is lock-free and bounded. What happens when the producer keeps producing faster than the consumer can consume?

A lock-free queue solves the handoff, not the capacity problem. If the producer offers 1,200 samples per second and the consumer can process 1,000, the queue grows by 200 items per second. A 64-slot ring fills in 0.32 seconds. After that, the producer must block, drop, overwrite, or change the work. The system's behavior is now defined by the overload policy, whether or not the team wrote one down.

This lesson makes the policy explicit. It also shows why a larger buffer is not a latency fix: it buys time, but it also adds waiting for every item that sits behind the backlog.

## Little's law and the backlog

For a stable system, **Little's law** says:

$$
L = \lambda W,
$$

where $L$ is the average number of items in the system, $\lambda$ is the arrival rate, and $W$ is the average time an item spends in the system. If 1,000 items/s arrive and each spends 400 µs in the queue plus service, the average occupancy is $1{,}000 \times 0.0004 = 0.4$ items. That is small.

Now suppose the consumer's service rate falls to 800 items/s while arrivals stay at 1,000. The backlog grows at 200 items/s. The queue is not in a steady state; it is accumulating delay. If the buffer holds 64 items, the 65th item finds it full after 320 ms. The latency of an item that waits behind 64 items is roughly 64 times the service time, plus its own service. A 1 ms service time gives a 65 ms wait. The deadline was 1 ms.

A bigger buffer moves the failure later and increases the worst-case wait. It does not increase the consumer's rate. Use the buffer to absorb bursts, not to hide a persistent deficit.

## Four policies

When the queue is full, choose one:

**Block the producer.** The producer waits until space is available. This applies backpressure to the source, which may be correct for a file reader or a batch job. On a real-time input path, blocking may cause the source to drop data anyway, or may stall a thread that has other deadlines.

**Drop the newest item.** Keep the existing queued work and reject the new item. This preserves order and bounds the queue, but the newest sample may be the most useful one, especially in control.

**Overwrite the oldest item.** Keep the newest item and discard the oldest. This favors freshness and bounds latency, but it breaks the guarantee that every item is processed. It is often right for telemetry or a control loop that only cares about the latest state.

**Shed load before the queue.** Detect overload and reduce the work or the input rate: sample less often, aggregate, or reject a class of requests. This is a system-level policy, not a queue flag. It requires knowing which work is optional.

There is no universally correct policy. A market-data feed may need every message and prefer backpressure or lossless buffering. A control loop may prefer the newest sample and discard stale ones. An audio path may prefer a small dropout over a growing delay. Write the policy down, test it, and expose a counter for every discarded or overwritten item.

## Buffer size is a latency decision

A queue decouples producer and consumer in time. That decoupling is useful during a short burst and dangerous during a persistent mismatch. The maximum wait an item can experience is roughly the buffer capacity times the service time, plus the service time of the items ahead of it. If the deadline is 1 ms and the consumer takes 100 µs per item, a 10-item buffer can already consume the entire budget before the new item is touched.

Size the buffer from the burst you must absorb, the deadline, and the service rate:

$$
C_{\max} \approx \frac{T_{\text{burst}} \cdot (r_{\text{in}} - r_{\text{out}})}{1},
$$

where $T_{\text{burst}}$ is the burst duration and the rates are items per second. Add margin for the consumer's own variability. Then decide what happens when the estimate is wrong. The buffer is a shock absorber, not a promise.

## Measure the policy

The [tail-latency model lab](../../labs/06-tail-latency/README.md) can be adapted to a queue with a slow consumer. Run three cases:

1. consumer faster than the producer, with a small buffer;
2. consumer slower than the producer, with a large buffer;
3. consumer slower than the producer, with an overwrite policy.

Record p50, p99, maximum latency, and the number of dropped or overwritten items. The large-buffer case may show lower loss and much higher latency. The overwrite case may show bounded latency and visible loss. Neither is "better" without the requirement.

Do not report only the average latency of the items that were processed. That ignores the items that were dropped and the time spent waiting in the backlog. Report the fate of every item, or state clearly that the measurement excludes loss.

## Apply it to the controller

The controller's requirement is freshness: the actuator should use the most recent sensor sample. A ring that preserves every sample can build a backlog and command the actuator from stale data. A single-slot "latest sample" mailbox with an overwrite policy may be the better fit. The producer writes the newest sample and increments a sequence number; the consumer reads the newest complete sample and detects whether it missed one.

If the control law needs a contiguous history for a filter, the policy is more complex. The filter may need every sample in order, or it may be able to reset when a sample is lost. That is a control-system question, not only a queue question. Write down the consequence of a gap before choosing a policy.

## Check your understanding

1. Why does a larger buffer not fix a persistent producer-consumer mismatch?
2. What does Little's law relate?
3. Why is "drop the newest" sometimes worse than "overwrite the oldest" for control?

**Answers:** (1) It delays the failure and increases the worst-case wait; it does not increase the consumer's rate. (2) Average items in the system, arrival rate, and time in the system. (3) Control often cares about the latest state; keeping old queued items can make the output staler than dropping them.

## Sources

- John D. C. Little, "A Proof for the Queuing Formula: L = λW," *Operations Research*, 1961.
- [Linux network queue disciplines](https://docs.kernel.org/networking/) for practical drop and queue policies, used here as an analogy rather than a prescription.
- Martin Thompson's writing on queues and backpressure for the distinction between buffering and flow control.
- The [Compute Premier](https://github.com/neucine/compute-premier) pipeline lessons for the throughput-versus-latency trade-off.
