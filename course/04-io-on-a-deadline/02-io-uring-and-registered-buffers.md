# 4.2 io_uring and registered buffers

**Question:** If the boundary crossing is the cost, can we cross it once for many operations and let the kernel work asynchronously?

`io_uring` is a Linux interface for asynchronous I/O built around two shared memory rings. The application places requests in a **submission queue (SQ)**. The kernel places results in a **completion queue (CQ)**. The application can submit many requests with one `io_uring_enter` call, or let a kernel thread poll the submission queue so no call is needed at all.

The name is not a metaphor: the queues really are rings in memory shared between user space and the kernel. The kernel reads request structures called **submission queue entries (SQEs)** and writes completion structures called **completion queue entries (CQEs)**. The application must follow the ring's memory-ordering rules, just as it does for an SPSC queue.

## The basic loop

```c
struct io_uring ring;
io_uring_queue_init(depth, &ring, 0);

struct io_uring_sqe *sqe = io_uring_get_sqe(&ring);
io_uring_prep_read(sqe, fd, buffer, length, offset);
io_uring_submit(&ring);

struct io_uring_cqe *cqe;
io_uring_wait_cqe(&ring, &cqe);
int result = cqe->res;
io_uring_cqe_seen(&ring, cqe);
```

The real lab uses fixed buffers and batches reads and writes. The shape is the same: prepare, submit, wait for completions, consume them, and reuse the entries.

## Registered buffers and files

Normally, the kernel must pin the pages of a user buffer for the duration of an I/O operation, then unpin them. Pinning is expensive when repeated for every small operation. `io_uring_register_buffers` registers a fixed set of buffers once. The application then uses the buffer index in a fixed-buffer request. The kernel can reuse the pinned pages across many operations.

Registered files work the same way: the application registers a set of file descriptors, then refers to them by index. This avoids repeated file-table lookups and allows the kernel to prepare state ahead of time.

Registration is not free. It consumes locked memory, and the buffers must remain valid for the lifetime of the registration. If the application frees or remaps a registered buffer, the kernel may write into memory it no longer owns. Treat the registered arena as a long-lived resource with a clear owner.

## Batching and polling

Batching reduces the number of `io_uring_enter` calls. The application prepares several SQEs, calls submit once, and consumes several CQEs. The kernel can process the requests in parallel where the device allows it.

`IORING_SETUP_SQPOLL` starts a kernel thread that polls the submission queue. The application writes an SQE and updates the tail index; the kernel thread notices it without a syscall. This is true zero-syscall submission, but it burns a CPU and may require privileges. It is useful when the submission rate is high and a dedicated core is available. It is wasteful for a low-rate controller.

`IORING_SETUP_IOPOLL` polls the device for completions instead of relying on interrupts. It can reduce completion latency for fast storage, but it requires a device and file system that support polling, and it consumes CPU. Check the kernel and device documentation before assuming it works.

## What the lab measures

The [io_uring lab](../../labs/05-io-uring/README.md) copies a file using batched reads and writes with registered buffers. It checks the output against the input. It is a correctness and mechanics lab, not a latency benchmark: the files are small and the page cache may serve them. To measure the device path, use a file larger than memory, drop caches carefully, or use `O_DIRECT` with the required alignment. State which cache state you measured.

The lab prints the batch size and the number of bytes. It does not prove that `io_uring` is faster than `read`/`write` for your workload. For a small file already in page cache, ordinary buffered I/O may win. The benefit appears when there are many operations, a real device, and a need to overlap work.

## The costs that remain

`io_uring` reduces syscall and pinning overhead. It does not remove:

- the device's own latency;
- the cost of copying data, unless a zero-copy path is used;
- the need to manage buffer lifetimes;
- completion processing on the application's core;
- kernel scheduling and interrupt behavior.

It also adds complexity. The application must handle partial completions, errors per CQE, cancellation, and shutdown. A bug in the ring indices can corrupt memory. The API is powerful and sharp.

## Apply it to the controller

If the controller reads a high-rate sensor stream from a file or a socket, a small `io_uring` ring with registered buffers can reduce per-sample overhead. But the controller also needs a bounded latency, not just throughput. A batch of 32 samples may be efficient and still add 32 sample periods of delay if the consumer waits for the batch to fill. Use a batch limit and a timeout, or submit as soon as data is available.

If the input rate is one sample per millisecond, the syscall overhead is probably not the dominant term. Measure before adding the complexity. The tail may be in scheduling or memory, where `io_uring` does not help.

## Check your understanding

1. What are the submission and completion queues?
2. What does registering buffers avoid?
3. When can `io_uring` make latency worse?

**Answers:** (1) Shared-memory rings where the application places requests and the kernel posts results. (2) Repeated pinning and unpinning of user pages for each operation. (3) When batching waits for more work, when completion processing is delayed, or when the added complexity introduces bugs.

## Sources

- Jens Axboe, "Efficient IO with io_uring," the original design article.
- [`io_uring(7)`](https://man7.org/linux/man-pages/man7/io_uring.7.html) for the current interface and restrictions.
- [`io_uring(7)`](https://man7.org/linux/man-pages/man7/io_uring.7.html) and [`io_uring_setup(2)`](https://man7.org/linux/man-pages/man2/io_uring_setup.2.html) for the system-call surface.
- [liburing](https://github.com/axboe/liburing) for the reference user-space library used by the lab.
