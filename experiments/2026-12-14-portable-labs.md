# Portable lab results: 2026-12-14

These are actual runs on the author's machine. They are evidence about this configuration, not hardware guarantees.

## Setup

- Machine: Apple Silicon Mac, 10 physical cores, macOS/Darwin 25.6.0, arm64
- Compiler: Apple clang 21.0.0
- Build: `cc -O2 -std=c11 -Wall -Wextra -pthread`
- Linux-only labs: not run. `io_uring` and the kernel isolation checks need Linux.

## Lab 1: wake-up lateness

Command:

```sh
./labs/01-latency-budget/jitter --samples 2000 --period-us 1000
```

Result:

```text
requested_period_us=1000 samples=2000 warmup=100
mean_us=334.567 p50_us=337.000 p99_us=487.000 p99.9_us=877.000 p99.99_us=1151.000 max_us=1151.000
early=0 late_gt_1ns=2000 late_gt_period=1 (0.0500%)
histogram_us: <=1:0 <=5:0 <=10:0 <=20:11 <=50:6 <=100:5 <=200:41 <=500:1928 <=1000:8 <=2000:1 <=5000:0 >5000:0
```

The median lateness is about 337 µs. On this machine, `nanosleep` wakes well after the requested deadline even when the process is otherwise idle. The histogram is tight around 300–500 µs, with a small tail. This is a wake-up measurement, not an end-to-end application measurement.

The constant offset is useful to investigate rather than subtract. Possible causes include the platform's timer resolution and coalescing, scheduler wake-up cost, and the `nanosleep` path. The lab does not distinguish them. A busy-wait until the deadline is the obvious follow-up experiment; it should reduce lateness and consume a core.

## Lab 2: false sharing

Command:

```sh
./labs/02-false-sharing/false_sharing --threads 4 --iterations 5000000 --samples 3
```

Result:

```text
threads=4 iterations=5000000 samples=3
packed_median_s=0.199819 packed_min_s=0.149102 packed_max_s=0.205195
padded_median_s=0.010178 padded_min_s=0.008979 padded_max_s=0.012288
median_speedup=19.63x
```

The packed layout was about 20 times slower in the median of three samples. The counters are relaxed atomics on adjacent addresses; the packed case puts all four on the same coherence line, and the padded case gives each its own 128-byte allocation. The gap supports the false-sharing explanation. It does not measure the number of coherence transfers, and the exact ratio will vary with the processor and thread placement.

## Lab 3: SPSC ring

Command:

```sh
./labs/03-spsc-ring/spsc_ring --messages 1000000
```

Result:

```text
messages=1000000 elapsed_s=0.032004 throughput_mps=31.25
correctness=ok
```

The ring transferred one million messages in order with no loss. Throughput is reported for this run only; it is not a latency measurement, and the consumer did no work beyond receiving the value.

## Lab 4: page faults

Commands:

```sh
./labs/04-page-faults/page_faults --mb 64
./labs/04-page-faults/page_faults --mb 64 --prefault
```

Results:

```text
mb=64 mode=lazy startup_s=0.000000 hot_s=0.005693
hot_minor_faults=4096 hot_major_faults=0 checksum=0
total_minor_faults=4387 total_major_faults=1

mb=64 mode=prefault startup_s=0.004744 hot_s=0.000639
hot_minor_faults=0 hot_major_faults=0 checksum=2088960
total_minor_faults=4693 total_major_faults=4
```

The lazy run took 4,096 minor faults in the hot phase. The pre-faulted run moved that work to startup and took zero in the hot phase. The total fault count is similar; the placement in time is different. The checksum differs because the pre-fault phase writes a pattern and the lazy phase reads zeroed pages; the checksum is a sanity check, not a data comparison.

## Lab 6: tail-latency model

Command:

```sh
python3 labs/06-tail-latency/tail_latency.py
```

Result:

```text
mode samples p50_us p99_us p99.9_us max_us late_over_period span_us
open-loop 100000 200.0 200.0 16200.0 20200.0 456 99999200.0
closed-loop 100000 200.0 200.0 200.0 20200.0 19 20380000.0
```

Both modes use the same 20 ms stall every 5,000 requests. The closed-loop p99.9 looks healthy at 200 µs, but its maximum still contains the stall. The open-loop p99.9 exposes the backlog. The closed-loop run also completes far fewer requests in the same simulated span. This is the coordinated-omission lesson in numbers.

## Not run

- `labs/05-io-uring/uring_copy`: Linux-only, requires `liburing`.
- `labs/07-isolation/check_isolation.sh`: reads Linux kernel state.
- `labs/08-capstone/pipeline_model.py`: run as a model, but its results are planning output, not hardware evidence.

The course keeps these labs as exercises with explicit requirements. It does not invent results for them.
