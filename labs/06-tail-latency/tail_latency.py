#!/usr/bin/env python3
"""Compare open-loop and closed-loop latency measurement.

This is a model, not a hardware benchmark. It shows how a closed-loop client
can hide a stall because it stops sending while it waits for a response.
"""

import argparse
import math
from dataclasses import dataclass


def percentile(values, fraction):
    if not values:
        return 0.0
    ordered = sorted(values)
    index = min(len(ordered) - 1, max(0, math.ceil(fraction * len(ordered)) - 1))
    return ordered[index]


@dataclass
class Result:
    name: str
    samples: int
    p50: float
    p99: float
    p999: float
    maximum: float
    late: int
    span: float


def simulate(open_loop, samples, period_us, service_us, stall_us, stall_every):
    intended = []
    for i in range(samples):
        intended.append(i * period_us)

    latencies = []
    completion = 0.0
    served = 0

    if open_loop:
        for arrival in intended:
            start = max(arrival, completion)
            duration = service_us
            if served > 0 and served % stall_every == 0:
                duration += stall_us
            completion = start + duration
            latencies.append(completion - arrival)
            served += 1
        span = completion
    else:
        for _ in intended:
            start = completion
            duration = service_us
            if served > 0 and served % stall_every == 0:
                duration += stall_us
            completion = start + duration
            latencies.append(duration)
            served += 1
        span = completion

    return Result(
        name="open-loop" if open_loop else "closed-loop",
        samples=samples,
        p50=percentile(latencies, 0.50),
        p99=percentile(latencies, 0.99),
        p999=percentile(latencies, 0.999),
        maximum=max(latencies),
        late=sum(1 for value in latencies if value > period_us),
        span=span,
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--samples", type=int, default=100000)
    parser.add_argument("--period-us", type=float, default=1000.0)
    parser.add_argument("--service-us", type=float, default=200.0)
    parser.add_argument("--stall-us", type=float, default=20000.0)
    parser.add_argument("--stall-every", type=int, default=5000)
    args = parser.parse_args()

    if args.samples < 1 or args.period_us <= 0 or args.service_us <= 0:
        parser.error("samples, period, and service must be positive")
    if args.stall_every < 1:
        parser.error("stall-every must be at least 1")

    results = [
        simulate(True, args.samples, args.period_us, args.service_us,
                 args.stall_us, args.stall_every),
        simulate(False, args.samples, args.period_us, args.service_us,
                 args.stall_us, args.stall_every),
    ]

    print("mode samples p50_us p99_us p99.9_us max_us late_over_period span_us")
    for result in results:
        print(
            f"{result.name} {result.samples} {result.p50:.1f} {result.p99:.1f} "
            f"{result.p999:.1f} {result.maximum:.1f} {result.late} {result.span:.1f}"
        )

    print()
    print("The closed-loop p99.9 can look healthy because the client stops sending")
    print("during the stall. The open-loop run records the wait from the intended")
    print("schedule and exposes the backlog. Both use the same service times.")


if __name__ == "__main__":
    main()
