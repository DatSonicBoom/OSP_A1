# Operating Systems Principles: Project 1

Developed by:
- Joshua / Catherine Moylan (s3906557)
- Ridge Tagala (s3934367)

All work written in C11 using the `pthread.h` library.

See `References.md` for references used.

# Compilation

The following `make` commands are available:

- `make all`: performs `make mmcopier` and `make mscopier`
- `make mmcopier`: produces the `mmcopier` executable (Task 1)
- `make mscopier`: produces the `mscopier` executable (Task 2)
- `make clean`: removes the `mmcopier` and `mscopier` executables

# `mmcopier` (Task 1):

`mmcopier` uses multithreading to simultaneously copy files from a source directory to a destination directory. Each file is copied by one thread, and the files must be named `source1.txt`, `source2.txt`, ... `source(n).txt` for `n` threads.

Usage: `./mmcopier <n> <source_dir> <destination_dir>`
- `<n>` is the number of files to copy (and the amount of threads to use), where `0 < n <= 10`.
- `<source_dir>` is the directory containing the files to be copied.
- `<destination_dir>` is the directory where the new files will be generated.

# `mscopier` (Task 2):

`mscopier` uses multithreading to model the producer-consumer problem by copying a file to another location.

Usage: `./mscopier <n> <source_file> <destination_file>`
- `<n>` is the amount of producer and consumer threads to create (such that the total amount of additional threads created will be `2 * n`), where `2 < n <= 10`.
- `<source_file>` is the file to be copied.
- `<destination_file>` is the location to copy the file to.

# Testing

Our programs were tested with the following `valgrind` commands:

- Memory leak check: `valgrind --leak-check=yes`
- Memory correctness check: `valgrind --track-origins=yes --leak-check=full --show-leak-kinds=all`