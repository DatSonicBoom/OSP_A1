#include <ctype.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VOID_PTR_SUCCESS ((void*) &SUCCESS_CONSTANT)
#define VOID_PTR_FAILURE ((void*) &FAILURE_CONSTANT)

#define TEMP_BUFFER_LENGTH 200
#define QUEUE_LENGTH 20

#define MIN_N 2
#define MAX_N 10
#define MAX_CHARS_N 2

// Constants
const static char* USAGE_STR =
    "Usage: mscopier <n> <source_file> <destination_file>";

const static int SUCCESS_CONSTANT = 0;
const static int FAILURE_CONSTANT = 1;

static pthread_mutex_t queueMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t queueCondition = PTHREAD_COND_INITIALIZER;

// Global Variables
static char tempBuffer[TEMP_BUFFER_LENGTH];
static char* lines[QUEUE_LENGTH];
static unsigned short first = 0;
static unsigned short last = 0;

static bool globalStopFlag = false;
static FILE* sourceFile;
static FILE* destFile;

bool queueIsFull() {
    return (((first + 1) % QUEUE_LENGTH) == last);
}

bool queueIsEmpty() {
    return (first == last);
}

bool addToQueue(const char* s) {

    // Return false if queue is full
    if (queueIsFull()) return false;

    // Decrement the "last" index
    last = (last - 1) % QUEUE_LENGTH;

    // Copy the string to the "last" position
    lines[last][strlen(s)];
    strcpy(lines[last], s);

    // Return true
    return true;
}

char* peekFromQueue() {
    return lines[first];
}

bool removeFromQueue() {

    // Return false if queue is empty
    if (queueIsEmpty()) return false;

    // Reset the string at the "first" position
    lines[first] = NULL;

    // Decrement the "first" index
    first = (first - 1) % QUEUE_LENGTH;

    // Return true
    return true;
}

void* producer() {

    while (!globalStopFlag) {

        // Activate mutex lock
        pthread_mutex_lock(&queueMutex);

        // If the queue is full, wait until it is not
        while (queueIsFull() && !globalStopFlag) {
            pthread_cond_wait(&queueCondition, &queueMutex);
        }

        // If any stop conditions have been encountered (including the global
        // stop flag), raise the global stop flag (if not already) and halt
        if (globalStopFlag || ferror(sourceFile) || ferror(destFile)) {
            globalStopFlag = true;
            break;
        }

        // Get the current line from the file
        unsigned i = 0;
        while (i < TEMP_BUFFER_LENGTH - 1) {

            // Get the current character
            char c = fgetc(sourceFile);

            // Raise global stop flag and exit if the character is EOF
            if (c == EOF) {
                globalStopFlag = true;
                break;
            }

            // Add the character to the temporary buffer
            tempBuffer[i] = c;

            // Exit if the added character was whitespace
            if (isspace(c)) break;

            // Increment counter
            i += 1;
        }
        tempBuffer[i] = '\0';

        // Add the line to the queue
        addToQueue(tempBuffer);

        // Deactivate mutex lock
        pthread_mutex_unlock(&queueMutex);

        // Send signal through condition variable
        pthread_cond_signal(&queueCondition);
    }

    // Exit
    bool success = !ferror(sourceFile) && !ferror(destFile) && globalStopFlag;
    return success ? VOID_PTR_SUCCESS : VOID_PTR_FAILURE;
}

void* consumer() {

    while (!globalStopFlag) {

        // Activate mutex lock
        pthread_mutex_lock(&queueMutex);

        // If the queue is empty, wait until it is not
        while (queueIsEmpty() && !globalStopFlag) {
            pthread_cond_wait(&queueCondition, &queueMutex);
        }

        // If any stop conditions have been encountered (including the global
        // stop flag), raise the global stop flag (if not already) and halt
        if (globalStopFlag || ferror(sourceFile) || ferror(destFile)) {
            globalStopFlag = true;
            break;
        }

        // Write the current line from the queue
        const char* line = peekFromQueue();
        fwrite(line, sizeof(destFile[0]), TEMP_BUFFER_LENGTH, destFile);

        // Advance the queue
        removeFromQueue();

        // Deactivate mutex lock
        pthread_mutex_unlock(&queueMutex);

        // Send signal through condition variable
        pthread_cond_signal(&queueCondition);
    }

    // Exit
    bool success = !ferror(sourceFile) && !ferror(destFile) && globalStopFlag;
    return success ? VOID_PTR_SUCCESS : VOID_PTR_FAILURE;
}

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

    // Open the source file
    sourceFile = fopen(argv[2], "r");

    // Halt and display error if the source file cannot be accessed
    if (!sourceFile) {
        printf("Error: could not access %s\n", argv[2]);
        return EXIT_FAILURE;
    }

    // Open the destination file
    destFile = fopen(argv[3], "w");

    // Halt and display error if the destination file cannot be accessed
    if (!destFile) {
        printf("Error: could not access %s\n", argv[3]);
        fclose(sourceFile);
        return EXIT_FAILURE;
    }

    // Create and run n consumers
    pthread_t consumers[n];
    for (unsigned i = 0; i < n; ++i) {
        pthread_create(&consumers[i], NULL, consumer, NULL);
    }

    // Create and run n producers
    pthread_t producers[n];
    for (unsigned i = 0; i < n; ++i) {
        pthread_create(&producers[i], NULL, producer, NULL);
    }

    // Join all producer threads
    for (unsigned i = 0; i < n; ++i) {
        pthread_join(producers[i], NULL);
    }

    // Join all consumer threads
    for (unsigned i = 0; i < n; ++i) {
        pthread_join(consumers[i], NULL);
    }

    // Close all files
    fclose(sourceFile);
    fclose(destFile);

    // Exit
    return EXIT_SUCCESS;
}