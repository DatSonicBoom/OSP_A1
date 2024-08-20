# Operating Systems Principles: Project 1
Developed by:
- Joshua / Catherine Moylan (s3906557)
- Ridge Tagala (s3934367)

# Compilation
Todo

`make mmcopier`.

# Task 1: 
Usage: `./mmcopier <n> <source_dir> <destination_dir>`
- Where `<n>` is the number of threads you would like used to copy, where 0 < n <= 10
- For `<source_dir>` and `<destination_dir>`, specify the whole directory by copying the file location (Windows) or using the command `pwd` (Linux/WSL) to get the directory file path, like so: `/home/ridge/OS/cpp/week3/source_dir /home/ridge/OS/cpp/week3`

Task 1 is written using the latest version of C++ (C++20), but can also be run on C++17 without any problem.

# Valgrind Memory checking 
To check if any memory leaks are present in the program, we use a program called `valgrind`.

To run a memory check, type in the following command: `valgrind --leak-check=yes ./<executable_name>`

For task 1 (as an example), this would be: `valgrind --leak-check=yes ./mmcopier`

# Valgrind memory Correctness checking
To check if all accesses to memory is correct, we also use `valgrind`.

To do this, run the command: `valgrind --track-origins=yes --leak-check=full --show-leak-kinds=all <executable_name> args`

For task 1 (also as an example), this would be: `valgrind --track-origins=yes --leak-check=full --show-leak-kinds=all mmcopier <n> <source_dir> <destination_dir>`