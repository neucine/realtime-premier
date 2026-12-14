# Lab 5: Batched I/O with io_uring

This Linux lab copies a 1 MB file through an `io_uring` ring using registered buffers. It batches reads and writes, consumes completions, and checks that the output matches the input.

The lab supports [Lesson 4.2](../../course/04-io-on-a-deadline/02-io-uring-and-registered-buffers.md). The shell is Linux-only because `io_uring` is a Linux interface. The lesson's reasoning about the boundary is still useful on other systems.

## Build and run

Install `liburing` first. On Ubuntu or Debian:

```sh
sudo apt install -y liburing-dev
```

From the repository root:

```sh
make labs/05-io-uring/uring_copy
cd labs/05-io-uring
./uring_copy
```

The program creates `uring_input.bin`, copies it to `uring_output.bin`, and prints the byte count. It uses relative paths by default, so run it from the lab directory or pass explicit paths.

## Predict first

- Is this a latency benchmark or a mechanics benchmark?
- Will the page cache serve the reads? What does that mean for the timing?
- What does registering the buffers remove?
- Does the program still cross the user-kernel boundary? When?

This is a correctness and mechanics lab. It does not time the copy, and the file is small enough that the page cache may hide the device. To measure the device path, use a file larger than memory, a cold cache, or `O_DIRECT` with the alignment the filesystem requires. State which cache state you measured.

## Inspect the ring

The program:

1. creates a queue with depth 32;
2. registers 32 fixed buffers once;
3. prepares a batch of reads and submits them with one wait;
4. consumes the read completions;
5. prepares the matching writes and submits them;
6. consumes the write completions;
7. compares the output with the input.

The fixed buffer index in `io_uring_prep_read_fixed` refers to the registered array. The buffer must stay valid until the operation completes. The program keeps the buffers alive until after the ring is destroyed.

## Extend

- Print the time for the read and write phases separately.
- Use a 1 GB file and compare with `read`/`write` on the same machine.
- Add `IORING_SETUP_SQPOLL` and see what privileges and CPU cost it requires. Do not assume it works in a container.
- Add an error path test by closing the output file early. Check that the completion error is reported and the buffers are freed.

Keep the kernel version, liburing version, file size, cache state, and raw output in an [experiment note](../../experiments/TEMPLATE.md).
