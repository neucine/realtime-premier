#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef __linux__
#include <sched.h>
#endif

#define MAX_THREADS 64
#define CACHELINE 128

typedef struct {
    _Atomic unsigned long long value;
} PackedCounter;

typedef struct {
    _Atomic unsigned long long value;
    unsigned char padding[CACHELINE - sizeof(_Atomic unsigned long long)];
} PaddedCounter;

typedef struct {
    _Atomic unsigned long long *counter;
    unsigned long long iterations;
    struct StartGate *gate;
    int cpu;
} ThreadArg;

typedef struct StartGate {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int waiting;
    int parties;
    int generation;
} StartGate;

static int gate_init(StartGate *gate, int parties) {
    gate->waiting = 0;
    gate->parties = parties;
    gate->generation = 0;
    if (pthread_mutex_init(&gate->mutex, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&gate->cond, NULL) != 0) {
        pthread_mutex_destroy(&gate->mutex);
        return -1;
    }
    return 0;
}

static void gate_destroy(StartGate *gate) {
    pthread_cond_destroy(&gate->cond);
    pthread_mutex_destroy(&gate->mutex);
}

static void gate_wait(StartGate *gate) {
    pthread_mutex_lock(&gate->mutex);
    int generation = gate->generation;
    gate->waiting++;
    if (gate->waiting == gate->parties) {
        gate->waiting = 0;
        gate->generation++;
        pthread_cond_broadcast(&gate->cond);
    } else {
        while (generation == gate->generation) {
            pthread_cond_wait(&gate->cond, &gate->mutex);
        }
    }
    pthread_mutex_unlock(&gate->mutex);
}

static void maybe_pin(int cpu) {
#ifdef __linux__
    if (cpu < 0) {
        return;
    }
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    (void)pthread_setaffinity_np(pthread_self(), sizeof(set), &set);
#else
    (void)cpu;
#endif
}

static void *worker(void *opaque) {
    ThreadArg *arg = opaque;
    maybe_pin(arg->cpu);
    gate_wait(arg->gate);
    for (unsigned long long i = 0; i < arg->iterations; i++) {
        atomic_fetch_add_explicit(arg->counter, 1, memory_order_relaxed);
    }
    return NULL;
}

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

static double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static int run_once(int threads, unsigned long long iterations, int padded,
                    int pin, double *seconds) {
    void *memory = NULL;

    if (padded) {
        if (posix_memalign(&memory, CACHELINE,
                           (size_t)threads * sizeof(PaddedCounter)) != 0) {
            return -1;
        }
        PaddedCounter *p = memory;
        for (int i = 0; i < threads; i++) {
            atomic_init(&p[i].value, 0);
        }
    } else {
        memory = calloc((size_t)threads, sizeof(PackedCounter));
        if (memory == NULL) {
            return -1;
        }
        PackedCounter *p = memory;
        for (int i = 0; i < threads; i++) {
            atomic_init(&p[i].value, 0);
        }
    }

    pthread_t tids[MAX_THREADS];
    ThreadArg args[MAX_THREADS];
    StartGate gate;
    if (gate_init(&gate, threads) != 0) {
        free(memory);
        return -1;
    }

    double start = now_seconds();
    for (int i = 0; i < threads; i++) {
        args[i].counter = padded ? &((PaddedCounter *)memory)[i].value
                                 : &((PackedCounter *)memory)[i].value;
        args[i].iterations = iterations;
        args[i].gate = &gate;
        args[i].cpu = pin >= 0 ? (pin + i) : -1;
        if (pthread_create(&tids[i], NULL, worker, &args[i]) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            free(memory);
            return -1;
        }
    }
    for (int i = 0; i < threads; i++) {
        pthread_join(tids[i], NULL);
    }
    *seconds = now_seconds() - start;
    gate_destroy(&gate);

    int ok = 1;
    for (int i = 0; i < threads; i++) {
        unsigned long long got =
            atomic_load_explicit(padded ? &((PaddedCounter *)memory)[i].value
                                       : &((PackedCounter *)memory)[i].value,
                                 memory_order_relaxed);
        if (got != iterations) {
            fprintf(stderr, "correctness error: counter %d = %llu, expected %llu\n",
                    i, got, iterations);
            ok = 0;
        }
    }

    free(memory);
    return ok ? 0 : -1;
}

static void usage(const char *program) {
    fprintf(stderr,
            "usage: %s [--threads N] [--iterations N] [--samples N] [--pin CPU]\n",
            program);
}

int main(int argc, char **argv) {
    int threads = 4;
    unsigned long long iterations = 10000000ULL;
    int samples = 5;
    int pin = -1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc) {
            threads = (int)strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--iterations") == 0 && i + 1 < argc) {
            iterations = strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--samples") == 0 && i + 1 < argc) {
            samples = (int)strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--pin") == 0 && i + 1 < argc) {
            pin = (int)strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else {
            usage(argv[0]);
            return 2;
        }
    }

    if (threads < 1 || threads > MAX_THREADS || iterations < 1 || samples < 1) {
        fprintf(stderr, "threads must be 1..%d; other values must be positive\n",
                MAX_THREADS);
        return 2;
    }

    PackedCounter probe;
    atomic_init(&probe.value, 0);
    if (!atomic_is_lock_free(&probe.value)) {
        fprintf(stderr, "warning: 64-bit atomics are not lock-free on this target\n");
    }

    double packed[MAX_THREADS];
    double padded[MAX_THREADS];
    int n = samples > MAX_THREADS ? MAX_THREADS : samples;

    for (int i = 0; i < n; i++) {
        if (run_once(threads, iterations, 0, pin, &packed[i]) != 0 ||
            run_once(threads, iterations, 1, pin, &padded[i]) != 0) {
            return 1;
        }
    }

    qsort(packed, (size_t)n, sizeof(*packed), cmp_double);
    qsort(padded, (size_t)n, sizeof(*padded), cmp_double);
    double pm = packed[n / 2];
    double dm = padded[n / 2];

    printf("threads=%d iterations=%llu samples=%d\n", threads, iterations, n);
    printf("packed_median_s=%.6f packed_min_s=%.6f packed_max_s=%.6f\n",
           pm, packed[0], packed[n - 1]);
    printf("padded_median_s=%.6f padded_min_s=%.6f padded_max_s=%.6f\n",
           dm, padded[0], padded[n - 1]);
    printf("median_speedup=%.2fx\n", dm > 0 ? pm / dm : 0.0);
    printf("note: the gap is evidence about this machine, not a coherence-counter measurement\n");
    return 0;
}
