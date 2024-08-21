// task 2 - multi-threaded single file copying 

// required libraries 
#include <pthread.h> // threads library
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>

// create a structure to store the source and destination file paths and the file index
