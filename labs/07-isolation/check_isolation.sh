#!/usr/bin/env bash

echo "== Platform =="
uname -a

if [[ "$(uname -s)" != "Linux" ]]; then
    echo
    echo "This checklist reads Linux kernel state. The model labs still run here,"
    echo "but the isolation checks below need a Linux machine."
    exit 0
fi

echo
echo "== Kernel command line =="
cat /proc/cmdline

echo
echo "== Isolated CPUs =="
if [[ -r /sys/devices/system/cpu/isolated ]]; then
    isolated="$(cat /sys/devices/system/cpu/isolated)"
    if [[ -n "$isolated" ]]; then
        echo "PASS: $isolated"
    else
        echo "WARN: no isolated CPUs configured"
    fi
else
    echo "UNKNOWN: /sys/devices/system/cpu/isolated is not readable"
fi

echo
echo "== Tickless CPUs (nohz_full) =="
if [[ -r /sys/devices/system/cpu/nohz_full ]]; then
    nohz="$(cat /sys/devices/system/cpu/nohz_full)"
    if [[ -n "$nohz" ]]; then
        echo "PASS: $nohz"
    else
        echo "WARN: no tickless CPUs configured"
    fi
else
    echo "UNKNOWN: /sys/devices/system/cpu/nohz_full is not readable"
fi

echo
echo "== RT throttling =="
if [[ -r /proc/sys/kernel/sched_rt_runtime_us ]]; then
    printf 'sched_rt_runtime_us=%s sched_rt_period_us=%s\n' \
        "$(cat /proc/sys/kernel/sched_rt_runtime_us)" \
        "$(cat /proc/sys/kernel/sched_rt_period_us)"
else
    echo "UNKNOWN: RT throttling parameters are not readable"
fi

echo
echo "== Transparent huge pages =="
if [[ -r /sys/kernel/mm/transparent_hugepage/enabled ]]; then
    cat /sys/kernel/mm/transparent_hugepage/enabled
else
    echo "UNKNOWN: THP status is not readable"
fi

echo
echo "== Static huge pages =="
grep -i huge /proc/meminfo 2>/dev/null || echo "UNKNOWN: no huge-page counters"

echo
echo "== Interrupt counts (top 12 by CPU) =="
if [[ -r /proc/interrupts ]]; then
    head -n 1 /proc/interrupts
    awk 'NR > 1 {print}' /proc/interrupts | sort -k2 -nr | head -n 12
    echo "Check that the hot core is not receiving managed device interrupts."
else
    echo "UNKNOWN: /proc/interrupts is not readable"
fi

echo
echo "== Current affinity =="
if command -v taskset >/dev/null 2>&1; then
    taskset -pc $$
else
    echo "UNKNOWN: taskset is not installed"
fi

echo
echo "== Measurement tools =="
for tool in cyclictest oslat perf bpftrace; do
    if command -v "$tool" >/dev/null 2>&1; then
        echo "FOUND: $tool"
    else
        echo "MISSING: $tool"
    fi
done

echo
echo "== What this does not prove =="
echo "A configured flag is not evidence that the core stayed quiet."
echo "Add a trace of sched_switch and a cyclictest run with the worker's"
echo "affinity and priority. Keep the kernel version and raw output."
