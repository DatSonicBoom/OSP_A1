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

`mmcopier` uses multithreading to simultaneously copy files from a source directory to a destination directory. Each file is copied by one thread, and the files must be named `source1.txt`, `source2.txt`, ... `source(n).txt` for `n` files.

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

## Use of mutexes and condition variables in `mscopier.c`
**Use in static memory:**
- `37`: Mutex declaration in static memory (`queueMutex`)
- `38`: Condition variable declaration in static memory, representing whether the queue is empty (`queueNotEmptyCond`)
- `39`: Condition variable declaration in static memory, representing whether the queue is full (`queueNotFullCond`)

**Use in producer thread:**
- `192`: `queueMutex` marks beginning of critical zone
- `204`: `queueNotFullCond` potentially causes thread to sleep if the queue is full, while inside the critical zone marked by `queueMutex`
- `246`: `queueMutex` marks end of critical zone
- `249`: Signal sent through `queueNotEmptyCond`, potentially awakening a consumer thread sleeping due to the queue being empty

**Use in consumer thread:**
- `298`: `queueMutex` marks beginning of critical zone
- `310`: `queueNotEmptyCond` potentially causes thread to sleep if the queue is empty, while inside the critical zone marked by `queueMutex`
- `335`: `queueMutex` marks end of critical zone
- `338`: Signal sent through `queueNotFullCond`, potentially awakening a producer thread sleeping due to the queue being full

**Use in main thread:**
- `403`: `queueMutex` initialised
- `411`: `queueNotEmptyCond` initialised
- `420`: `queueNotFullCond` initialised
- `415`, `424`, `470`: `queueMutex` destroyed
- `425`, `473`: `queueNotEmptyCond` destroyed
- `474`: `queueNotFullCond` destroyed

# Testing

Our programs were tested with the following `valgrind` commands:

- Memory leak check: `valgrind --leak-check=yes`
- Memory correctness check: `valgrind --track-origins=yes --leak-check=full --show-leak-kinds=all`