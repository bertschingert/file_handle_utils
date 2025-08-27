// SPDX-License-Identifier: MIT
// Copyright 2025 Thomas Bertschinger

#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <liburing.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define IORING_OP_OPEN_BY_HANDLE_AT 64

static struct file_handle *get_file_handle(void)
{
	struct file_handle *h = calloc(1, sizeof *h + MAX_HANDLE_SZ);
	if (!h) {
		fprintf(stderr, "Out of memory.\n");
		exit(1);
	}

	h->handle_bytes = MAX_HANDLE_SZ;
	return h;
}

/*
 * Assuming ret is the return value from an fread() call, validate it and halt
 * the program if it was an error.
 */
void check_read(int ret)
{
	if (ret < 0) {
		fprintf(stderr, "Error reading from stdin: %s\n", strerror(errno));
		exit(1);
	}
	if (ret != 1) {
		fprintf(stderr, "Short read from stdin\n");
		exit(1);
	}
}

/*
 * Read in a file handle from stdin and validate that it is reasonable.
 */
struct file_handle *read_file_handle(void)
{
	struct file_handle *handle = get_file_handle();
	unsigned int handle_bytes;
	int handle_type;

	/* Read in file handle size: */
	int ret = fread(&handle_bytes, sizeof handle_bytes, 1, stdin);
	check_read(ret);
	if (handle_bytes > MAX_HANDLE_SZ) {
		fprintf(stderr, "Unexpected large value for handle_bytes: %u\n", handle_bytes);
		exit(1);
	}

	/* Read in handle type: */
	ret = fread(&handle_type, sizeof handle_type, 1, stdin);
	check_read(ret);

	/* Read in f_handle: */
	ret = fread(&handle->f_handle, handle_bytes, 1, stdin);
	check_read(ret);

	handle->handle_bytes = handle_bytes;
	handle->handle_type = handle_type;

	return handle;
}

int main(int argc, char *argv[])
{
	struct io_uring ring;
	struct io_uring_sqe *sqe;
	struct io_uring_cqe *cqe;
	int mount_fd;
	int ret;

	if (argc != 2) {
		fprintf(stderr, "Usage: %s MOUNTPOINT\n"
				"\tReads a file handle from stdin, and tries to open it relative to MOUNTPOINT.\n",
				argv[0]);
		return 1;
	}

	struct file_handle *handle = read_file_handle();

	mount_fd = open(argv[1], O_RDONLY);
	if (mount_fd < 0) {
		fprintf(stderr, "Could not open mountpoint: %s\n", strerror(errno));
		return 1;
	}

	ret = io_uring_queue_init(8, &ring, 0);
        if (ret < 0) {
		fprintf(stderr, "io_uring_queue_init() failed: %s\n", strerror(errno));
		return 1;
	}
	sqe = io_uring_get_sqe(&ring);
	if (!sqe) {
		fprintf(stderr, "Getting sqe failed.\n");
		return 1;
	}
	/*
	 * Prep the sqe - not using liburing because open_by_handle_at() support
	 * is not upstream
	 */
	sqe->opcode = IORING_OP_OPEN_BY_HANDLE_AT;
	sqe->fd = mount_fd;
	sqe->addr = (__u64) handle;

	/* Submit the sqe */
	ret = io_uring_submit(&ring);
	if (ret != 1) {
		fprintf(stderr, "Error submitting sqe.\n");
		return 1;
	}

	/* Wait for the result: */
	ret = io_uring_wait_cqe(&ring, &cqe);
	if (ret != 0) {
		fprintf(stderr, "Error getting a completion: %s\n", strerror(errno));
		return 1;
	}

	io_uring_cqe_seen(&ring, cqe);

	printf("Result: %d\n", cqe->res);

	return 0;
}
