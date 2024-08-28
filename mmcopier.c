#include <ctype.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Macros
#define VOID_PTR_SUCCESS ((void*) &SUCCESS_CONSTANT)
#define VOID_PTR_FAILURE ((void*) &FAILURE_CONSTANT)

#define MIN_N 1
#define MAX_N 10
#define MAX_CHARS_N 2

// Structs
typedef struct {
    char* sourceDir;    // pointer to source file path
    char* destDir;      // pointer to destination file path
    unsigned n;         // file index declared as integer
} copy_file_args_t;

// Constants
const static char* USAGE_STR =
    "Usage: mmcopier <n> <source_dir> <destination_dir>";

const static char* FILENAME_PREFIX = "source";
const static char* FILENAME_SUFFIX = ".txt";

const static int SUCCESS_CONSTANT = 0;
const static int FAILURE_CONSTANT = 1;

// Global Variables
static char* sourceDir = NULL;
static char* destDir = NULL;

// Function Declarations
void* copyFile(void*);
int main(int, char**);

/*
 * Copies a file from a source directory to a destination directory. Intended to
 * be executed through a pthread.
 * 
 * Example:
 * / sourceDir = "source_dir"   \
 * | destDir = "dest_dir"       |
 * | FILENAME_PREFIX = "source" | => / Moves source_dir/source5.txt to \
 * | FILENAME_SUFFIX = ".txt"   |    \ dest_dir/source5.txt            /
 * \ n = 5                      /
 * 
 * Note that this function parses an unsigned* from the void* parameter.
 * 
 * Contract: Assumes that n is no greater
 */
void* copyFile(void* param) {

    // Parse argument to struct
    copy_file_args_t* data = (copy_file_args_t*) param;

    // Get file index as a string
    char indexStr[5];
    sprintf(indexStr, "%d", data->n);

    // Calculate length of source filename
    unsigned long sourceFilenameLength = 10;
    sourceFilenameLength += strlen(FILENAME_PREFIX);
    sourceFilenameLength += strlen(FILENAME_SUFFIX);
    sourceFilenameLength += strlen(data->sourceDir);
    sourceFilenameLength += strlen(indexStr);

    // Generate source filename
    char sourceFilename[sourceFilenameLength];
    sprintf(sourceFilename, "%s/source%d.txt", data->sourceDir, data->n);

    // Generate a file pointer for the source file
    FILE* sourceFile = fopen(sourceFilename, "r");

    // Halt and display error if the source file cannot be accessed
    if (!sourceFile) {
        printf("Error: could not access %s\n", sourceFilename);
        return VOID_PTR_FAILURE;
    }

    // Calculate length of destination filename
    unsigned long destFilenameLength = 10;
    destFilenameLength += strlen(FILENAME_PREFIX);
    destFilenameLength += strlen(FILENAME_SUFFIX);
    destFilenameLength += strlen(data->destDir);
    destFilenameLength += strlen(indexStr);

    // Generate destination filename
    char destFilename[destFilenameLength];
    sprintf(destFilename, "%s/source%d.txt", data->destDir, data->n);

    // Generate a file pointer for the destination file
    FILE* destFile = fopen(destFilename, "w");

    // Halt and display error if the destination file cannot be accessed
    if (!destFile) {
        printf("Error: could not access %s\n", destFilename);
        fclose(sourceFile);
        return VOID_PTR_FAILURE;
    }

    // Copy file contents from source file to destination file
    int c = fgetc(sourceFile);
    while (c != EOF && !ferror(sourceFile) && !ferror(destFile)) {
        fputc(c, destFile);
        c = fgetc(sourceFile);
    }

    // Display error if there is an error reading the source file
    if (ferror(sourceFile)) {
        printf("Error reading from %s\n", sourceFilename);
        fclose(sourceFile);
        fclose(destFile);
        return VOID_PTR_FAILURE;
    }

    // Display error if there is an error writing to the destination file
    if (ferror(destFile)) {
        printf("Error writing to %s\n", destFilename);
        fclose(sourceFile);
        fclose(destFile);
        return VOID_PTR_FAILURE;
    }

    // Close both files
    fclose(sourceFile);
    fclose(destFile);

    // Print success message
    printf("Successfully copied %s to %s\n", sourceFilename, destFilename);

    // Exit
    return VOID_PTR_SUCCESS;
}

// Main method
int main(int argc, char** argv) {

    // Halt and display error if there are not three arguments
    if (argc != 4) {
        puts(USAGE_STR);
        puts("Incorrect amount of args");
        return EXIT_FAILURE;
    }

    // Halt and display error if the first argument has a non-numeric character
    for (char* c = argv[1]; *c; ++c) {
        if (!isdigit(*c)) {
            puts(USAGE_STR);
            puts("First arg not a valid number");
            return EXIT_FAILURE;
        }
    }

    // Parse the first argument to an int
    unsigned n = atoi(argv[1]);

    // Halt and display error if the first argument is out of bounds
    if (n < MIN_N || n > MAX_N || strlen(argv[1]) > MAX_CHARS_N) {
        puts(USAGE_STR);
        puts("First arg out of bounds");
        return EXIT_FAILURE;
    }

    // Store the location of the directory arguments in global static memory
    sourceDir = argv[2];
    destDir = argv[3];

    // Create and run n pthreads to copy each file
    pthread_t threads[n];
    copy_file_args_t functionArgs[n];
    for (unsigned i = 0; i < n; ++i) {

        // Construct the arguments for the pthread
        functionArgs[i].sourceDir = sourceDir;
        functionArgs[i].destDir = destDir;
        functionArgs[i].n = i + 1;

        // Run the pthread with the arguments
        pthread_create(&threads[i], NULL, copyFile, &functionArgs[i]);
    }

    // Join all pthreads, counting successful outcomes
    unsigned totalSuccess = 0;
    for (unsigned i = 0; i < n; ++i) {

        void* returnValue = NULL;
        pthread_join(threads[i], &returnValue);

        unsigned* parsedReturnValue = (unsigned*) returnValue;
        totalSuccess += (*parsedReturnValue == 0);
    }

    // Print total successful outcomes
    printf("Successfully copied %d of %d files\n", totalSuccess, n);

    // Exit
    return (totalSuccess > 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}