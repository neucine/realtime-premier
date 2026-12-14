#define _GNU_SOURCE

#include <fcntl.h>
#include <liburing.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <unistd.h>

#define QUEUE_DEPTH 32
#define BLOCK_SIZE 4096
#define FILE_BLOCKS 256

static int compare_files(const char *a, const char *b) {
    FILE *fa = fopen(a, "rb");
    FILE *fb = fopen(b, "rb");
    if (fa == NULL || fb == NULL) {
        if (fa != NULL) fclose(fa);
        if (fb != NULL) fclose(fb);
        return -1;
    }

    unsigned char buf_a[BLOCK_SIZE];
    unsigned char buf_b[BLOCK_SIZE];
    int equal = 1;
    for (;;) {
        size_t na = fread(buf_a, 1, sizeof(buf_a), fa);
        size_t nb = fread(buf_b, 1, sizeof(buf_b), fb);
        if (na != nb || memcmp(buf_a, buf_b, na) != 0) {
            equal = 0;
            break;
        }
        if (na == 0) {
            break;
        }
    }
    fclose(fa);
    fclose(fb);
    return equal ? 0 : -1;
}

static int create_input(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        perror(path);
        return -1;
    }
    unsigned char block[BLOCK_SIZE];
    for (size_t i = 0; i < sizeof(block); i++) {
        block[i] = (unsigned char)(i * 31u + 7u);
    }
    for (int i = 0; i < FILE_BLOCKS; i++) {
        if (fwrite(block, 1, sizeof(block), fp) != sizeof(block)) {
            perror("fwrite");
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);
    return 0;
}

static int drain_completions(struct io_uring *ring, int expected) {
    struct io_uring_cqe *cqe;
    unsigned head = 0;
    int completed = 0;
    io_uring_for_each_cqe(ring, head, cqe) {
        if (cqe->res < 0) {
            fprintf(stderr, "completion failed: %s\n", strerror(-cqe->res));
            return -1;
        }
        if (cqe->res != BLOCK_SIZE) {
            fprintf(stderr, "short completion: %d bytes\n", cqe->res);
            return -1;
        }
        completed++;
    }
    io_uring_cq_advance(ring, (unsigned)completed);
    return completed == expected ? 0 : -1;
}

int main(int argc, char **argv) {
    const char *in_path = argc > 1 ? argv[1] : "uring_input.bin";
    const char *out_path = argc > 2 ? argv[2] : "uring_output.bin";

    if (argc > 3) {
        fprintf(stderr, "usage: %s [input] [output]\n", argv[0]);
        return 2;
    }
    if (create_input(in_path) != 0) {
        return 1;
    }

    int in_fd = open(in_path, O_RDONLY);
    int out_fd = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (in_fd < 0 || out_fd < 0) {
        perror("open");
        if (in_fd >= 0) close(in_fd);
        if (out_fd >= 0) close(out_fd);
        return 1;
    }

    struct io_uring ring;
    int init_result = io_uring_queue_init(QUEUE_DEPTH, &ring, 0);
    if (init_result < 0) {
        fprintf(stderr, "io_uring_queue_init: %s\n", strerror(-init_result));
        close(in_fd);
        close(out_fd);
        return 1;
    }

    int status = 0;
    struct iovec iovs[QUEUE_DEPTH];
    memset(iovs, 0, sizeof(iovs));
    int registered = 0;
    for (int i = 0; i < QUEUE_DEPTH; i++) {
        iovs[i].iov_base = aligned_alloc(BLOCK_SIZE, BLOCK_SIZE);
        iovs[i].iov_len = BLOCK_SIZE;
        if (iovs[i].iov_base == NULL) {
            fprintf(stderr, "aligned_alloc failed\n");
            status = 1;
            goto cleanup;
        }
    }

    int register_result = io_uring_register_buffers(&ring, iovs, QUEUE_DEPTH);
    if (register_result < 0) {
        fprintf(stderr, "io_uring_register_buffers: %s\n",
                strerror(-register_result));
        status = 1;
        goto cleanup;
    }
    registered = 1;

    size_t total_bytes = (size_t)FILE_BLOCKS * BLOCK_SIZE;
    off_t offset = 0;

    while ((size_t)offset < total_bytes) {
        int batch = 0;
        for (int i = 0; i < QUEUE_DEPTH; i++) {
            off_t block_offset = offset + (off_t)i * BLOCK_SIZE;
            if ((size_t)block_offset >= total_bytes) {
                break;
            }
            struct io_uring_sqe *sqe = io_uring_get_sqe(&ring);
            if (sqe == NULL) {
                fprintf(stderr, "submission queue full\n");
                status = 1;
                goto cleanup;
            }
            io_uring_prep_read_fixed(sqe, in_fd, iovs[i].iov_base, BLOCK_SIZE,
                                     block_offset, i);
            batch++;
        }

        int submit_result = io_uring_submit_and_wait(&ring, batch);
        if (submit_result < 0) {
            fprintf(stderr, "io_uring_submit_and_wait(read): %s\n",
                    strerror(-submit_result));
            status = 1;
            goto cleanup;
        }
        if (drain_completions(&ring, batch) != 0) {
            status = 1;
            goto cleanup;
        }

        for (int i = 0; i < batch; i++) {
            struct io_uring_sqe *sqe = io_uring_get_sqe(&ring);
            if (sqe == NULL) {
                fprintf(stderr, "submission queue full\n");
                status = 1;
                goto cleanup;
            }
            io_uring_prep_write_fixed(sqe, out_fd, iovs[i].iov_base, BLOCK_SIZE,
                                      offset + (off_t)i * BLOCK_SIZE, i);
        }
        submit_result = io_uring_submit_and_wait(&ring, batch);
        if (submit_result < 0) {
            fprintf(stderr, "io_uring_submit_and_wait(write): %s\n",
                    strerror(-submit_result));
            status = 1;
            goto cleanup;
        }
        if (drain_completions(&ring, batch) != 0) {
            status = 1;
            goto cleanup;
        }

        offset += (off_t)batch * BLOCK_SIZE;
    }

    close(in_fd);
    close(out_fd);
    in_fd = -1;
    out_fd = -1;

    if (compare_files(in_path, out_path) != 0) {
        fprintf(stderr, "output does not match input\n");
        status = 1;
        goto cleanup;
    }

    printf("copied_bytes=%zu block_size=%d queue_depth=%d correctness=ok\n",
           total_bytes, BLOCK_SIZE, QUEUE_DEPTH);

cleanup:
    if (in_fd >= 0) close(in_fd);
    if (out_fd >= 0) close(out_fd);
    if (registered) io_uring_unregister_buffers(&ring);
    io_uring_queue_exit(&ring);
    for (int i = 0; i < QUEUE_DEPTH; i++) {
        free(iovs[i].iov_base);
    }
    return status;
}
