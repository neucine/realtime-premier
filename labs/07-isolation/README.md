# Lab 7: Isolation checklist

This Linux script prints the kernel command line, isolated and tickless CPUs, RT throttling, huge-page state, interrupt counts, current affinity, and the measurement tools it can find. It is a checklist, not a proof.

The lab supports [Lesson 5.2](../../course/05-the-operating-system/02-isolate-the-hot-path.md).

## Run

```sh
chmod +x labs/07-isolation/check_isolation.sh
./labs/07-isolation/check_isolation.sh
```

The script only reads state. It does not change kernel parameters. Run it before and after a boot-parameter change so you can see what actually changed.

## Read the result

- A non-empty `isolated` file means the kernel accepted the isolation request.
- A non-empty `nohz_full` file means the tickless request was accepted.
- `/proc/interrupts` shows where interrupts are landing. A hot core with a growing device interrupt count is a problem.
- `taskset -pc $$` shows the shell's affinity, not your worker's. Check the worker process separately.
- The presence of `cyclictest` or `bpftrace` only means the tool is installed.

## Add evidence

The script cannot show what ran on the hot core. Add:

```sh
sudo bpftrace -e 'tracepoint:sched:sched_switch /cpu >= 2/ { @[comm] = count(); }'
```

and a `cyclictest` run with the same affinity and priority as the worker. Keep the kernel version, command line, and raw output.

## Extend

- Add a check for the CPU frequency governor.
- Add a check for the IRQ affinity of a specific device.
- Add a cpuset v2 partition check if your system uses cpusets instead of `isolcpus`.
- Add a `perf sched` trace of the hot core.

If the script reports `WARN`, do not change the system just to make it green. First decide whether the missing configuration is relevant to your deadline. Unit 5 explains the trade-offs.
