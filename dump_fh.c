// SPDX-License-Identifier: MIT
// Copyright 2025 Thomas Bertschinger

#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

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

int main(int argc, char *argv[])
{
	if (argc != 2) {
		fprintf(stderr, "Usage: %s FILE\n"
				"\tWrites the file handle of FILE to stdout.\n"
				"\tThis blindly interprets struct file_handle as a string of bytes, so it should\n"
				"\tonly be read on a system with the same endianness as the system which wrote it.\n",
				argv[0]);
		return 1;
	}

	struct file_handle *handle = get_file_handle();
	int mount_id;
	int ret = name_to_handle_at(AT_FDCWD, argv[1], handle, &mount_id, 0);
	if (ret != 0) {
		fprintf(stderr, "name_to_handle_at(): %s\n", strerror(errno));
		return 1;
	}

	ret = fwrite(handle, sizeof *handle + handle->handle_bytes, 1, stdout);
	if (ret < 0) {
		fprintf(stderr, "Writing to stdout failed: %s\n", strerror(errno));
		return 1;
	}

	return 0;
}
