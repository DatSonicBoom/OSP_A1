# OS-Assignment-Sem2-2024

# Catherine (s3906557) and Ridge (s3934367)
# -------------------------------------------
# Valgrind Memory checking 
# to check if any memory leaks are present in the program, we use a program called valgrind.
# to run a memory check, type in the following command: 
#   valgrind --leak-check=yes ./(executable name)
# for task 1 (as an example), this would be:
# valgrind --leak-check=yes ./mmcopier
# -------------------------------------------
# Valgrind memory Correctness checking
# to check if all accesses to memory is correct, we also use valgrind. to
# do this, run the command: 
# valgrind --track-origins=yes --leak-check=full --show-leak-kinds=all (executable_name) args
# for task 1 (also as an example), this would be:
# valgrind --track-origins=yes --leak-check=full --show-leak-kinds=all mmcopier 5 /home/ridge/OS/cpp/week3/source_dir /home/ridge/OS/cpp/week3
# where 5 is denoted as n, the number of threads used to copy the txt files.
# -------------------------------------------
# Task 1: 
# usage: 
# ./mmcopier n source_dir destination_dir
# -------------------------------------------
# where n is the number of threads you would like used to copy, where n > 0, but <= 10
# for source_dir and destination_dir, specify the whole directory by copying the file location (windows) or using the command 'pwd' (Linux/WSL) to get the directory file path, like so: 
# /home/ridge/OS/cpp/week3/source_dir /home/ridge/OS/cpp/week3
# -------------------------------------------
# task 1 is written using the latest version of C++ (C++ 20), but can also be run on C++ 17 without any problem.
# to compile task 1, type:
# g++ -Wall -Werror -o mmcopier Task1.cpp
# flags '-Wall' and '-Werror' ensure that the program doesnt compile if any errors or warnings are present, while the '-o' flag is for naming the executable file. (a binary file) 
# -------------------------------------------
