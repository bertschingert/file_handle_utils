CC = gcc
CFLAGS = -Wall -luring

all: dump_fh uring_open_by_handle

dump_fh: dump_fh.c

uring_open_by_handle: uring_open_by_handle.c

clean:
	rm dump_fh uring_open_by_handle

.PHONY: all clean
