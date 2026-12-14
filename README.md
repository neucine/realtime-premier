# Real-Time Premier

A hands-on course on building software that meets a deadline, not just a fast average. You will learn to find the sources of latency and jitter in a Linux system, remove the ones you can control, measure the ones you cannot, and decide when a tuning step is worth its cost.

The running example is a 1 kHz control loop. A sensor sample arrives every millisecond, the program computes a control output, and the actuator must receive it before the next sample. A late answer is not a slower answer; it is a missed control cycle. The same reasoning applies to audio callbacks, market-data handlers, packet processors, robotics, and industrial controllers.

## What you will be able to do

- Turn a vague "make it faster" request into a deadline, a latency budget, and a measurement plan.
- Explain why an average can look healthy while a deadline is missed, and measure the tail instead.
- Find page faults, cache-line contention, lock wake-ups, syscall costs, and scheduler jitter in a running program.
- Choose between ordinary synchronization, a lock-free single-producer/single-consumer queue, batched I/O, and kernel bypass.
- Configure core isolation and real-time scheduling with evidence, and state clearly what remains unproven.
- Write a decision record that separates measured facts, assumptions, hardware limits, and operational risk.

## Start here

1. Read the [course map](CURRICULUM.md) to see how the units depend on one another.
2. Work through [Unit 1: the deadline, not the average](course/01-deadline-and-latency/README.md).
3. Run the [latency-budget lab](labs/01-latency-budget/README.md) on your machine.

Each lesson follows the same path: a concrete failure, the obvious first attempt, the mechanism that explains why it is not enough, a worked example, a measurement, and a self-check. The labs ask you to predict before you run, keep the raw output, and explain what the result does and does not prove.

## Read it in a browser

The [browser reader](reader/README.md) turns the course into a local web book with figures, formulas, and a review panel. It is built with Weiv:

```sh
npm --prefix reader ci
npm --prefix reader run build
python3 -m http.server 4173 --bind 127.0.0.1 --directory reader/dist
```

Open [the local reader](http://127.0.0.1:4173/) while the server is running.

## Course map

| Unit | Question inherited from the previous unit | What you build |
| --- | --- | --- |
| [1. The deadline, not the average](course/01-deadline-and-latency/README.md) | A 1 ms loop misses its deadline even though the mean is 200 µs | A latency budget, a jitter probe, and a tail-latency report |
| [2. Memory and determinism](course/02-memory-and-determinism/README.md) | The budget leaves no room for page faults or coherence traffic | A pre-faulted, cache-aware data path |
| [3. Coordination without sleeping](course/03-coordination/README.md) | Stages must hand work to one another without unpredictable wake-ups | A bounded SPSC ring and an overload policy |
| [4. I/O on a deadline](course/04-io-on-a-deadline/README.md) | The packet still crosses the kernel | A batched, registered-buffer I/O path and a bypass decision |
| [5. The operating system](course/05-the-operating-system/README.md) | The OS can still preempt, migrate, or interrupt the hot path | An isolation configuration and a measurement checklist |
| [6. Proof and operation](course/06-proof-and-operation/README.md) | The configuration looks right, but has it been proven? | A tail-latency study, a trace-driven diagnosis, and a decision record |

The units form a chain. Each answer exposes the next limit. They are not a checklist that every project must complete: a soft audio application may stop after Unit 3, while a hard real-time controller needs Unit 5 and 6.

## Hardware and software

The portable labs build with a C11 compiler and `pthreads` on Linux or macOS. The kernel-facing labs `04-page-faults`, `05-io-uring`, and `07-isolation` are Linux-specific; their lessons state what to expect on other systems and offer a model where possible. You do not need a real-time kernel to read the course, but the isolation results will be weaker on a virtual machine or a shared cloud host.

On Ubuntu or Debian:

```sh
sudo apt update
sudo apt install -y build-essential liburing-dev linux-tools-generic rt-tests bpftrace python3
```

Build and run:

```sh
make
./labs/01-latency-budget/jitter
```

The `Makefile` prints which labs it skipped on your platform. Raw results should be kept in an [experiment note](experiments/TEMPLATE.md) with the machine, kernel, compiler, flags, warm-up, and sample count.

## Status

This is a first edition. It provides six units, eighteen lessons, eight labs, original diagrams, and a local browser reader. The portable labs have been run on the author's machine; Linux kernel experiments are exercises with explicit hardware requirements, not invented results. Vendor-specific profiling, production tracing at scale, and specialist hardware tuning remain follow-up work.

The [glossary](GLOSSARY.md) collects the terms introduced in the lessons. [Course design](COURSE_DESIGN.md) explains how the material is built and reviewed. [Sources](references/README.md) show where the ideas come from and what each source is used for.

This course is a companion to [Compute Premier](https://github.com/neucine/compute-premier). Compute Premier asks how to make a throughput-oriented workload fast. This course asks what happens when the requirement is not "fast on average" but "finished by a fixed time."
