#define _GNU_SOURCE

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <time.h>

#ifdef __linux__
#include <sys/prctl.h>
#endif

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

#define PAGE_BYTES 4096

static double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void fault_counts(long *minor, long *major) {
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) != 0) {
        *minor = -1;
        *major = -1;
        return;
    }
    *minor = usage.ru_minflt;
    *major = usage.ru_majflt;
}

static void usage(const char *program) {
    fprintf(stderr,
            "usage: %s [--mb N] [--prefault] [--lock]\n"
            "  --mb       buffer size in MiB (default 64)\n"
            "  --prefault touch every page before the timed phase\n"
            "  --lock     try mlockall on Linux\n",
            program);
}

int main(int argc, char **argv) {
    long mb = 64;
    int prefault = 0;
    int lock_memory = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--mb") == 0 && i + 1 < argc) {
            mb = strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--prefault") == 0) {
            prefault = 1;
        } else if (strcmp(argv[i], "--lock") == 0) {
            lock_memory = 1;
        } else if (strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else {
            usage(argv[0]);
            return 2;
        }
    }

    if (mb < 1 || mb > 4096) {
        fprintf(stderr, "mb must be between 1 and 4096\n");
        return 2;
    }

#ifdef __linux__
    if (lock_memory) {
        if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0) {
            fprintf(stderr, "warning: mlockall failed: %s\n", strerror(errno));
        }
    }
#else
    if (lock_memory) {
        fprintf(stderr, "warning: --lock is only implemented on Linux\n");
    }
#endif

    size_t bytes = (size_t)mb * 1024 * 1024;
    unsigned char *buffer =
        mmap(NULL, bytes, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (buffer == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    long minor_before = 0;
    long major_before = 0;
    long minor_after = 0;
    long major_after = 0;
    double startup_s = 0.0;
    double hot_s = 0.0;
    unsigned long long checksum = 0;

    if (prefault) {
        double start = now_seconds();
        for (size_t offset = 0; offset < bytes; offset += PAGE_BYTES) {
            buffer[offset] = (unsigned char)(offset >> 12);
        }
        startup_s = now_seconds() - start;
    }

    fault_counts(&minor_before, &major_before);
    double hot_start = now_seconds();
    for (size_t offset = 0; offset < bytes; offset += PAGE_BYTES) {
        checksum += buffer[offset];
    }
    hot_s = now_seconds() - hot_start;
    fault_counts(&minor_after, &major_after);

    printf("mb=%ld mode=%s startup_s=%.6f hot_s=%.6f\n",
           mb, prefault ? "prefault" : "lazy", startup_s, hot_s);
    printf("hot_minor_faults=%ld hot_major_faults=%ld checksum=%llu\n",
           minor_after - minor_before, major_after - major_before, checksum);
    printf("total_minor_faults=%ld total_major_faults=%ld\n",
           minor_after, major_after);
    printf("note: a page fault count is evidence about this run; it is not a latency distribution\n");

    munmap(buffer, bytes);
    return 0;
}
