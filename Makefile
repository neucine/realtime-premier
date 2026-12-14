CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -pthread

UNAME_S := $(shell uname -s)

PORTABLE = \
	labs/01-latency-budget/jitter \
	labs/02-false-sharing/false_sharing \
	labs/03-spsc-ring/spsc_ring \
	labs/04-page-faults/page_faults

LINUX_ONLY = \
	labs/05-io-uring/uring_copy

ALL = $(PORTABLE) $(if $(filter Linux,$(UNAME_S)),$(LINUX_ONLY),)

all: $(ALL)
	@if [ "$(UNAME_S)" != "Linux" ]; then \
		echo "Skipped Linux-only lab: labs/05-io-uring/uring_copy"; \
	fi

labs/01-latency-budget/jitter: labs/01-latency-budget/jitter.c
	$(CC) $(CFLAGS) $< -o $@

labs/02-false-sharing/false_sharing: labs/02-false-sharing/false_sharing.c
	$(CC) $(CFLAGS) $< -o $@

labs/03-spsc-ring/spsc_ring: labs/03-spsc-ring/spsc_ring.c
	$(CC) $(CFLAGS) $< -o $@

labs/04-page-faults/page_faults: labs/04-page-faults/page_faults.c
	$(CC) $(CFLAGS) $< -o $@

labs/05-io-uring/uring_copy: labs/05-io-uring/uring_copy.c
	$(CC) $(CFLAGS) $< -luring -o $@

clean:
	$(RM) $(PORTABLE) $(LINUX_ONLY) \
		labs/05-io-uring/uring_input.bin \
		labs/05-io-uring/uring_output.bin

.PHONY: all clean
