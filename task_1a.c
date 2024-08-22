#include <ctype.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define VOID_PTR_SUCCESS ((void*) &SUCCESS_CONSTANT)
#define VOID_PTR_FAILURE ((void*) &FAILURE_CONSTANT)

#define MIN_N 1
#define MAX_N 10
#define MAX_CHARS_N 2

// Constants
const static char* USAGE_STR =
    "Usage: mmcopier <n> <source_dir> <destination_dir>";

const static char* FILENAME_PREFIX = "source";
const static char* FILENAME_SUFFIX = ".txt";

const static char* ZERO = "0";
const static char* SLASH = "/";

const static int SUCCESS_CONSTANT = 0;
const static int FAILURE_CONSTANT = 1;

// Global Variables
static char* sourceDir = NULL;
static char* destDir = NULL;

// Function Declarations
void* copyFile(void*);
unsigned filenameLength(char*, unsigned);
unsigned numberLength(unsigned);
void generateFilename(char*, char*, unsigned);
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
 */
void* copyFile(void* param) {

    // Parse argument to unsigned
    unsigned* nPtr = (unsigned*) param;
    unsigned n = *nPtr;

    // Generate source filename
    char sourceFilename[filenameLength(sourceDir, n)];
    generateFilename(sourceFilename, sourceDir, n);

    // Generate a file pointer for the source file
    FILE* sourceFile = fopen(sourceFilename, "r");

    // Halt and display error if the source file cannot be accessed
    if (!sourceFile) {
        printf("Error: could not access %s\n", sourceFilename);
        return VOID_PTR_FAILURE;
    }

    // Generate destination filename
    char destFilename[filenameLength(destDir, n)];
    generateFilename(destFilename, destDir, n);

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

/*
 * Generates the length of a string created from a given directory, a given
 * number, and some constants.
 * 
 * The sum is created by adding:
 * - The length of all strings (excluding the null terminator)
 * - The length of the number as if it were parsed to a string
 * - One additional character for an additional forward-slash
 * - One additional character for a null terminator
 * 
 * Example:
 * / directory = "source_dir"   \
 * | FILENAME_PREFIX = "source" | => / 23, which is the length of \
 * | FILENAME_SUFFIX = ".txt"   |    \ "source_dir/source5.txt"   /
 * \ n = 5                      /
 */
unsigned filenameLength(char* directory, unsigned n) {

    // Begin the total at 2 for the slash and null terminator
    unsigned total = 2;

    // Add the length of the directory
    total += strlen(directory);

    // Add the length of the prefix
    total += strlen(FILENAME_PREFIX);

    // Add the length of n as if it were parsed
    total += numberLength(n);

    // Add the length of the suffix
    total += strlen(FILENAME_SUFFIX);

    // Return the total length
    return total;
}

/*
 * Generates the length in characters of a given number if converted to a
 * string.
 * 
 * Example:
 * [ n = 0 ] => 1
 * [ n = 5 ] => 1
 * [ n = 510 ] => 3
 */
unsigned numberLength(unsigned n) {

    // Begin the total at 0
    unsigned total = 0;

    // Set the total to 1 for 0
    if (n == 0) {
        total = 1;
    }

    // Add 1 for every base 10 digit for all other values of n
    else {
        while (n > 0) {
            n /= 10;
            total += 1;
        }
    }

    // Return the total
    return total;
}

/*
 * Generates a "source" filename in a given string using a given stirng, agiven
 * number and some constants.
 * 
 * Example:
 * / FILENAME_PREFIX = "source" \
 * | FILENAME_SUFFIX = ".txt"   | ==> [ filename = "source_dir/source5.txt" ]
 * | prefix = "source_dir"      |
 * \ n = 5                      /
 * 
 * Contract: Assumes that the provided string is of sufficient length
 */
void generateFilename(char* filename, char* prefix, unsigned n) {

    // Create a pointer for the current character
    char* current = filename;

    // Add the prefix, move the pointer
    strcpy(current, prefix);
    current += strlen(prefix);

    // Add the slash, move the pointer
    strcpy(current, SLASH);
    current += strlen(SLASH);

    // Add FILENAME_PREFIX, move the pointer
    strcpy(current, FILENAME_PREFIX);
    current += strlen(FILENAME_PREFIX);

    // Add '0' if n is 0, move the pointer
    if (n == 0) {
        strcpy(current, ZERO);
        current += strlen(ZERO);
    }

    // Add a string representation for n for all other values of n, move the
    // pointer
    else {
        unsigned nLength = numberLength(n);
        unsigned tempN = n;

        for (unsigned i = nLength; i > 0; --i) {
            char currentChar = ((char) tempN % 10) + '0';
            current[i - 1] = currentChar;
            tempN /= 10;
        }

        current += nLength;
    }

    // Add FILENAME_SUFFIX
    strcpy(current, FILENAME_SUFFIX);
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
    unsigned functionArgs[n];
    for (unsigned i = 0; i < n; ++i) {
        functionArgs[i] = i + 1;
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