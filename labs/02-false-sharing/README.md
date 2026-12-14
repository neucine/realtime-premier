# Lab 2: False sharing

This lab compares two layouts for per-thread counters. In the packed layout, all counters sit next to one another. In the padded layout, each counter starts on its own 128-byte boundary. Each thread updates only its own counter with a relaxed atomic add. The only intended difference is the address layout.

The lab supports [Lesson 2.1](../../course/02-memory-and-determinism/01-cache-lines-and-false-sharing.md).

## Build and run

From the repository root:

```sh
make labs/02-false-sharing/false_sharing
./labs/02-false-sharing/false_sharing --threads 4 --iterations 10000000 --samples 5
```

On Linux, add `--pin 2` to pin the first worker to CPU 2. Each subsequent worker uses the next CPU. Use CPUs that exist on the machine.

The program checks every counter after each run. It reports the median, minimum, and maximum time for each layout, plus the median speedup.

## Predict first

- At one thread, should there be a difference? Why or why not?
- At four threads, which layout should be faster?
- What happens if the machine has fewer physical cores than threads?
- What happens if both threads happen to run on the same core?

## Controls

Run with one, two, and four threads. The one-thread run is a control: there is no inter-core line sharing, so a large gap points to something other than false sharing.

Add a private-accumulation variant if you want a third comparison. Each thread keeps a local count in a register and writes the shared counter once at the end. Predict whether that is faster than padding. Explain the difference in terms of how often the shared line is touched.

## Interpret

A packed slowdown that grows with the number of writers supports the false-sharing hypothesis. It does not prove a specific number of coherence transfers. A profiler such as `perf c2c` can show cache-to-cache contention on Linux, but not every platform exposes the same events.

If the padded layout is slower, check the memory footprint and the access pattern. Padding can hurt a later scan, and a large array of padded counters may no longer fit in cache.

## Extend

- Change the alignment from 128 to 64 bytes. Does the result change on your machine?
- Put the counters in a struct that also contains a frequently read field. Predict which field causes interference.
- Run with more threads than physical cores. Explain why the result is not a clean test of inter-core sharing.

Keep the machine topology, compiler, flags, and raw output in an [experiment note](../../experiments/TEMPLATE.md).
