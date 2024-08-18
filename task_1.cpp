// task 1 - Multi-Thread file copying 

// including all required libraries
#include <pthread.h> // threads library
#include <unistd.h> //access to the POSIX operating system API
#include <dirent.h> // directory library
#include <sys/stat.h> // file status library
#include <sys/types.h> // data types library
#include <stdio.h> // standard input/output library
#include <stdlib.h> // standard library 
#include <string.h> // string library

// create a structure to store the source and destination file paths and the file index
typedef struct {
    char *source; // pointer to source file path declared as char 
    char *destination; // pointer to destination file path declared as char
    int file_index; // file index declared as integer
} thread_data_t; // variable name of the structure

// copy_file function, to copy the file from source to destination.
// takes in a pointer to argument and returns a void pointer
void* copy_file(void *arg) {
    thread_data_t *data = (thread_data_t *)arg;
    char src_path[256], dest_path[256];

    // create the source and destination file paths
    sprintf(src_path, "%s/source%d.txt", data->source, data->file_index);
    sprintf(dest_path, "%s/source%d.txt", data->destination, data->file_index);

    // open the source file in read mode
    FILE *src = fopen(src_path, "rb");
    if (!src) {
        perror("Failed to open source file"); // if source file failed to open, print error message
        pthread_exit(NULL);
    }

    FILE *dest = fopen(dest_path, "wb");
    if (!dest) {
        perror("Failed to open destination file"); // if destination file failed to open, print error message
        fclose(src); // close the source file
        pthread_exit(NULL); //exit the thread
    }

    
    char buffer[1024];
    size_t bytes;

    // read from the source file and write to the destination file
    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        fwrite(buffer, 1, bytes, dest);
    }

    fclose(src);
    fclose(dest);

    pthread_exit(NULL); //exit the thread
}

int main(int argc, char *argv[]) {

    // if number of arguments in terminal is not equal to 4, print usage message and return 1
    if (argc != 4) {
        fprintf(stderr, "Usage: %s n source_dir destination_dir\n", argv[0]);
        return 1;
    }

    // convert the first argument to an integer (using atoi function)
    int n = atoi(argv[1]);

    // if n is greater than 10, print error message and return 1 (only have 10 files, thus only need to use 10 threads for this scenario)
    if (n > 10) {
        fprintf(stderr, "Number of files should be <= 10\n");
        return 1;
    }

    // create an array of n threads and an array of n thread_data_t structures
    pthread_t threads[n];
    thread_data_t thread_data[n];

    /* ------------------ keep track of which threads are being used to copy ------------------ */

    // tells user that the files are being copied used n number of threads
    printf("Starting to copy %d files using %d threads.\n", n, n);

    // for each file, create a thread to copy the file
    for (int i = 0; i < n; i++) {
        thread_data[i].source = argv[2];
        thread_data[i].destination = argv[3];
        thread_data[i].file_index = i + 1;

        // if thread creation fails, print error message and return 1
        if (pthread_create(&threads[i], NULL, copy_file, &thread_data[i]) != 0) {
            perror("Failed to create thread");
            return 1;
        }

        // otherwise, print message that thread was created for file source(i).txt, where (i) is the file index matched with the threads. 
        // (eg. if i = 5, then if will copy 5 files using 5 threads, one thread each)
        printf("Thread %d created for file source%d.txt\n", i + 1, i + 1);
    }

    // wait for all threads to finish
    for (int i = 0; i < n; i++) {
        pthread_join(threads[i], NULL);
    }

    // after all threads have finished, print message that all files have been successfully copied 
    printf("All %d files copied successfully.\n", n);

    return 0;
}
