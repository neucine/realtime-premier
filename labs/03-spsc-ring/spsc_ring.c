#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdalign.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#define CPU_RELAX() _mm_pause()
#elif defined(__aarch64__)
#define CPU_RELAX() __asm__ __volatile__("yield" ::: "memory")
#else
#define CPU_RELAX() sched_yield()
#endif

#define RING_CAPACITY 4096
#define RING_MASK (RING_CAPACITY - 1)

typedef struct {
    alignas(64) atomic_size_t write_idx;
    size_t cached_read_idx;
    alignas(64) atomic_size_t read_idx;
    size_t cached_write_idx;
    alignas(64) uint64_t buffer[RING_CAPACITY];
} SpscRing;

typedef struct {
    SpscRing *ring;
    uint64_t messages;
    int pin;
} ThreadArg;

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

static void spsc_init(SpscRing *q) {
    atomic_init(&q->write_idx, 0);
    atomic_init(&q->read_idx, 0);
    q->cached_read_idx = 0;
    q->cached_write_idx = 0;
}

static bool spsc_push(SpscRing *q, uint64_t item) {
    const size_t w = atomic_load_explicit(&q->write_idx, memory_order_relaxed);
    const size_t next_w = w + 1;

    if (next_w - q->cached_read_idx > RING_CAPACITY) {
        q->cached_read_idx =
            atomic_load_explicit(&q->read_idx, memory_order_acquire);
        if (next_w - q->cached_read_idx > RING_CAPACITY) {
            return false;
        }
    }

    q->buffer[w & RING_MASK] = item;
    atomic_store_explicit(&q->write_idx, next_w, memory_order_release);
    return true;
}

static bool spsc_pop(SpscRing *q, uint64_t *item) {
    const size_t r = atomic_load_explicit(&q->read_idx, memory_order_relaxed);

    if (r == q->cached_write_idx) {
        q->cached_write_idx =
            atomic_load_explicit(&q->write_idx, memory_order_acquire);
        if (r == q->cached_write_idx) {
            return false;
        }
    }

    *item = q->buffer[r & RING_MASK];
    atomic_store_explicit(&q->read_idx, r + 1, memory_order_release);
    return true;
}

static void *producer(void *opaque) {
    ThreadArg *arg = opaque;
    maybe_pin(arg->pin);
    for (uint64_t i = 1; i <= arg->messages; i++) {
        while (!spsc_push(arg->ring, i)) {
            CPU_RELAX();
        }
    }
    return NULL;
}

static void *consumer(void *opaque) {
    ThreadArg *arg = opaque;
    maybe_pin(arg->pin >= 0 ? arg->pin + 1 : -1);
    uint64_t expected = 1;
    uint64_t value = 0;
    while (expected <= arg->messages) {
        if (spsc_pop(arg->ring, &value)) {
            if (value != expected) {
                fprintf(stderr, "ordering error: expected %llu, got %llu\n",
                        (unsigned long long)expected,
                        (unsigned long long)value);
                return (void *)1;
            }
            expected++;
        } else {
            CPU_RELAX();
        }
    }
    return NULL;
}

static double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void usage(const char *program) {
    fprintf(stderr, "usage: %s [--messages N] [--pin CPU]\n", program);
}

int main(int argc, char **argv) {
    uint64_t messages = 5000000ULL;
    int pin = -1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--messages") == 0 && i + 1 < argc) {
            messages = strtoull(argv[++i], NULL, 10);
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

    if (messages < 1) {
        fprintf(stderr, "messages must be positive\n");
        return 2;
    }

    SpscRing *ring = aligned_alloc(64, sizeof(*ring));
    if (ring == NULL) {
        perror("aligned_alloc");
        return 1;
    }
    spsc_init(ring);

    pthread_t prod;
    pthread_t cons;
    ThreadArg producer_arg = {ring, messages, pin};
    ThreadArg consumer_arg = {ring, messages, pin};
    void *consumer_result = NULL;

    double start = now_seconds();
    if (pthread_create(&cons, NULL, consumer, &consumer_arg) != 0 ||
        pthread_create(&prod, NULL, producer, &producer_arg) != 0) {
        fprintf(stderr, "pthread_create failed\n");
        free(ring);
        return 1;
    }
    pthread_join(prod, NULL);
    pthread_join(cons, &consumer_result);
    double elapsed = now_seconds() - start;

    int ok = consumer_result == NULL;
    printf("messages=%llu elapsed_s=%.6f throughput_mps=%.2f\n",
           (unsigned long long)messages, elapsed,
           (double)messages / elapsed / 1e6);
    printf("correctness=%s\n", ok ? "ok" : "failed");

    free(ring);
    return ok ? 0 : 1;
}
