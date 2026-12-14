# Lab 3: The SPSC ring

This lab transfers a sequence of integers from one producer thread to one consumer thread through a bounded ring buffer. The consumer checks that every value arrives exactly once and in order. The program prints elapsed time and throughput.

The lab supports [Lesson 3.2](../../course/03-coordination/02-the-spsc-ring.md).

## Build and run

From the repository root:

```sh
make labs/03-spsc-ring/spsc_ring
./labs/03-spsc-ring/spsc_ring --messages 5000000
```

On Linux, add `--pin 2` to pin the producer to CPU 2 and the consumer to CPU 3. The flags are ignored on macOS with a warning from the platform layer.

## Predict first

- Should the throughput be limited by the producer, the consumer, or the handoff?
- What happens when the ring capacity is reduced from 4096 to 4?
- What happens when both threads run on the same core?
- Does the correctness check still pass if the indices are relaxed instead of acquire/release?

The last question is a trap: a relaxed version may pass on one machine and fail on another. The language-level ordering argument is not a guarantee that a particular test run will fail visibly.

## Inspect the ordering

The producer writes the payload slot, then publishes the new `write_idx` with a release store. The consumer loads `write_idx` with an acquire load before reading the slot. The consumer then publishes `read_idx` with a release store, and the producer reloads it with an acquire load when it needs space.

The cached indices reduce cross-core traffic. They may be stale, but a stale value can only cause an unnecessary check or a temporary full/empty result. It must never allow a write past the consumer.

## Measure and interpret

Run with 1 million and 10 million messages. Record the median of several runs, not a single best result. The throughput is in millions of messages per second. A high number does not prove the queue is suitable for a deadline: the consumer may still fall behind when its work per item increases.

Change the consumer to perform a small amount of work per message. Predict what happens to throughput and to the ring's occupancy. If the consumer is slower than the producer, the ring fills and the producer spins. That is the overload problem in [Lesson 3.3](../../course/03-coordination/03-when-the-consumer-falls-behind.md).

## Extend

- Add a full-ring counter and a spin counter. How often does the producer wait?
- Add a second producer. Does the design still work? What has to change?
- Replace the integer payload with a struct and measure the effect of copying.
- Make the consumer sleep for 1 µs every 100 messages. Measure the latency distribution of the payloads.

Keep the machine, compiler, flags, message count, and raw output in an [experiment note](../../experiments/TEMPLATE.md).
