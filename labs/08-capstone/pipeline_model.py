#!/usr/bin/env python3
"""A planning model for a periodic sensor-to-actuator pipeline.

The model is intentionally small. It lets you compare queue capacity and
overload policies before running a hardware experiment. It is not a substitute
for one.
"""

import argparse
import math
from collections import deque


def percentile(values, fraction):
    if not values:
        return 0.0
    ordered = sorted(values)
    index = min(len(ordered) - 1, max(0, math.ceil(fraction * len(ordered)) - 1))
    return ordered[index]


def run(args):
    period = args.period_us
    arrivals = []
    for i in range(args.samples):
        arrivals.append(i * period)
        if args.burst_every > 0 and i % args.burst_every == 0 and i > 0:
            for j in range(1, args.burst_count + 1):
                arrivals.append(i * period + j * 50.0)
    arrivals.sort()

    queue = deque()
    latencies = []
    dropped = 0
    busy_until = 0.0
    served = 0

    def service_time():
        duration = args.service_us
        if args.stall_every > 0 and served > 0 and served % args.stall_every == 0:
            duration += args.stall_us
        return duration

    def accept(arrival):
        nonlocal dropped
        if len(queue) < args.capacity:
            queue.append(arrival)
            return
        if args.policy == "drop-newest":
            dropped += 1
        elif args.policy == "drop-oldest":
            queue.popleft()
            dropped += 1
            queue.append(arrival)
        elif args.policy == "latest":
            dropped += len(queue)
            queue.clear()
            queue.append(arrival)
        else:
            raise ValueError(f"unknown policy: {args.policy}")

    def drain_until(limit):
        nonlocal busy_until, served
        while queue and busy_until <= limit:
            arrival = queue.popleft()
            start = max(arrival, busy_until)
            busy_until = start + service_time()
            served += 1
            latencies.append(busy_until - arrival)

    for arrival in arrivals:
        drain_until(arrival)
        accept(arrival)

    drain_until(float("inf"))

    late = sum(1 for value in latencies if value > period)
    print("samples=%d capacity=%d policy=%s" % (args.samples, args.capacity, args.policy))
    print("processed=%d dropped=%d late_over_period=%d" % (len(latencies), dropped, late))
    print(
        "p50_us=%.1f p99_us=%.1f p99.9_us=%.1f max_us=%.1f"
        % (
            percentile(latencies, 0.50),
            percentile(latencies, 0.99),
            percentile(latencies, 0.999),
            max(latencies) if latencies else 0.0,
        )
    )
    print("note: this is a model; run the same scenario on the target before deciding")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--period-us", type=float, default=1000.0)
    parser.add_argument("--service-us", type=float, default=300.0)
    parser.add_argument("--stall-us", type=float, default=20000.0)
    parser.add_argument("--stall-every", type=int, default=500)
    parser.add_argument("--samples", type=int, default=100000)
    parser.add_argument("--capacity", type=int, default=64)
    parser.add_argument(
        "--policy",
        choices=["drop-newest", "drop-oldest", "latest"],
        default="drop-oldest",
    )
    parser.add_argument("--burst-every", type=int, default=30000)
    parser.add_argument("--burst-count", type=int, default=10)
    args = parser.parse_args()

    if args.samples < 1 or args.capacity < 1 or args.period_us <= 0:
        parser.error("samples, capacity, and period must be positive")
    if args.service_us <= 0 or args.stall_us < 0:
        parser.error("service must be positive and stall must be non-negative")

    run(args)


if __name__ == "__main__":
    main()
