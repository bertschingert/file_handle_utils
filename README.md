 # File Handle Utilities

A collection of programs for testing file handles on Linux. These programs
are not expected to be useful outside of testing and development purposes.

## dump_fh

Writes the file handle of the specified file to `stdout`.

```bash
$ ./dump_fh README.md | xxd
00000000: 0800 0000 0100 0000 e501 4c00 6f47 6118  ..........L.oGa.
```

## uring_open_by_fh

Reads a file handle from `stdin` and tries to open the corresponding file using
`io_uring`.
