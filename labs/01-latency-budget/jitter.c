#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef __linux__
#include <sched.h>
#include <sys/mman.h>
#endif

static long long nanos_between(const struct timespec *a, const struct timespec *b) {
    return (long long)(a->tv_sec - b->tv_sec) * 1000000000LL +
           (long long)(a->tv_nsec - b->tv_nsec);
}

static void add_ns(struct timespec *t, long long ns) {
    t->tv_sec += (time_t)(ns / 1000000000LL);
    t->tv_nsec += (long)(ns % 1000000000LL);
    if (t->tv_nsec >= 1000000000L) {
        t->tv_sec += 1;
        t->tv_nsec -= 1000000000L;
    }
}

static void sleep_until(const struct timespec *deadline) {
    struct timespec now;
    for (;;) {
        clock_gettime(CLOCK_MONOTONIC, &now);
        long long remaining = nanos_between(deadline, &now);
        if (remaining <= 0) {
            return;
        }
        struct timespec req = {
            .tv_sec = (time_t)(remaining / 1000000000LL),
            .tv_nsec = (long)(remaining % 1000000000LL),
        };
        while (nanosleep(&req, &req) != 0 && errno == EINTR) {
        }
    }
}

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

static void usage(const char *program) {
    fprintf(stderr,
            "usage: %s [--samples N] [--period-us N] [--lock] [--pin CPU]\n"
            "  --samples    recorded wake-ups after warm-up (default 10000)\n"
            "  --period-us  requested period in microseconds (default 1000)\n"
            "  --lock       try mlockall on Linux\n"
            "  --pin CPU    try to pin the process to one CPU on Linux\n",
            program);
}

int main(int argc, char **argv) {
    long samples = 10000;
    long period_us = 1000;
    int lock_memory = 0;
    int pin_cpu = -1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--samples") == 0 && i + 1 < argc) {
            samples = strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--period-us") == 0 && i + 1 < argc) {
            period_us = strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--lock") == 0) {
            lock_memory = 1;
        } else if (strcmp(argv[i], "--pin") == 0 && i + 1 < argc) {
            pin_cpu = (int)strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else {
            usage(argv[0]);
            return 2;
        }
    }

    if (samples < 10 || period_us < 10) {
        fprintf(stderr, "samples must be >= 10 and period-us must be >= 10\n");
        return 2;
    }

#ifdef __linux__
    if (lock_memory) {
        if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0) {
            fprintf(stderr, "warning: mlockall failed: %s\n", strerror(errno));
        }
    }
    if (pin_cpu >= 0) {
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(pin_cpu, &set);
        if (sched_setaffinity(0, sizeof(set), &set) != 0) {
            fprintf(stderr, "warning: sched_setaffinity(%d) failed: %s\n",
                    pin_cpu, strerror(errno));
        }
    }
#else
    if (lock_memory) {
        fprintf(stderr, "warning: --lock is only implemented on Linux\n");
    }
    if (pin_cpu >= 0) {
        fprintf(stderr, "warning: --pin is only implemented on Linux\n");
    }
#endif

    double *late = malloc((size_t)samples * sizeof(*late));
    if (late == NULL) {
        perror("malloc");
        return 1;
    }

    const long warmup = samples < 200 ? 20 : 100;
    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    for (long i = 0; i < warmup; i++) {
        add_ns(&next, (long long)period_us * 1000LL);
        sleep_until(&next);
    }

    long early = 0;
    long late_count = 0;
    long over_period = 0;
    double sum = 0.0;

    for (long i = 0; i < samples; i++) {
        add_ns(&next, (long long)period_us * 1000LL);
        sleep_until(&next);

        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        long long delay_ns = nanos_between(&now, &next);
        if (delay_ns < 0) {
            early++;
            delay_ns = 0;
        }
        double delay_us = (double)delay_ns / 1000.0;
        late[i] = delay_us;
        sum += delay_us;
        if (delay_us > period_us) {
            over_period++;
        }
        if (delay_us > 0.001) {
            late_count++;
        }
    }

    qsort(late, (size_t)samples, sizeof(*late), cmp_double);
    double p50 = late[(size_t)(samples * 50 / 100)];
    double p99 = late[(size_t)(samples * 99 / 100)];
    double p999 = late[(size_t)(samples * 999 / 1000)];
    double p9999 = late[(size_t)(samples * 9999 / 10000)];

    printf("requested_period_us=%ld samples=%ld warmup=%ld\n", period_us, samples, warmup);
    printf("mean_us=%.3f p50_us=%.3f p99_us=%.3f p99.9_us=%.3f p99.99_us=%.3f max_us=%.3f\n",
           sum / (double)samples, p50, p99, p999, p9999, late[samples - 1]);
    printf("early=%ld late_gt_1ns=%ld late_gt_period=%ld (%.4f%%)\n",
           early, late_count, over_period,
           100.0 * (double)over_period / (double)samples);

    const double edges[] = {1, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000};
    const size_t edge_count = sizeof(edges) / sizeof(edges[0]);
    printf("histogram_us:");
    size_t start = 0;
    for (size_t e = 0; e < edge_count; e++) {
        size_t end = start;
        while (end < (size_t)samples && late[end] <= edges[e]) {
            end++;
        }
        printf(" <=%.0f:%zu", edges[e], end - start);
        start = end;
    }
    printf(" >%.0f:%zu\n", edges[edge_count - 1], (size_t)samples - start);

    free(late);
    return 0;
}
