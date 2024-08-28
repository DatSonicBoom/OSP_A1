#include <ctype.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Macros
#define VOID_PTR_SUCCESS ((void*) &SUCCESS_CONSTANT)
#define VOID_PTR_FAILURE ((void*) &FAILURE_CONSTANT)

#define MAX_LINE_LENGTH 200
#define QUEUE_LENGTH 20

#define PRODUCER_SLEEP_TIME 2
#define CONSUMER_SLEEP_TIME 2

#define MIN_N 2
#define MAX_N 10
#define MAX_CHARS_N 2

// Constants
const static char* USAGE_STR =
    "Usage: mscopier <n> <source_file> <destination_file>";

const static int SUCCESS_CONSTANT = 0;
const static int FAILURE_CONSTANT = 1;

// Global Variables
static pthread_mutex_t queueMutex;
static pthread_cond_t queueNotEmptyCond;
static pthread_cond_t queueNotFullCond;

static char fileReadBuffer[MAX_LINE_LENGTH];

static char lines[QUEUE_LENGTH][MAX_LINE_LENGTH];
static int first = -1;  // First is where the next item IS
static int last = -1;   // Last is where the next item WILL BE INSERTED

static bool globalStopFlag = false;
static FILE* sourceFile;
static FILE* destFile;

// Function Declarations
bool queueIsFull();
bool queueIsEmpty();
bool addToQueue(const char* s);
char* peekFromQueue();
bool removeFromQueue();

/*
 * Returns TRUE if the queue is able to store at least one item, and FALSE if it
 * is not able to.
 * 
 * The return value of this method serves as an indication of whether executing
 * addToQueue() will be a successful operation.
 */
bool queueIsFull() {

    // If inserting a string at "last" would overwrite the string at "first",
    // the queue is full
    return (first == last && last != -1);
}

/*
 * Returns TRUE if there is no available item to be taken from the queue, and
 * FALSE if there is.
 * 
 * The return value of this method serves as an indication of whether executing 
 * 
 */
bool queueIsEmpty() {

    // If there is no "last" string, then the queue is empty
    return (last == -1);
}

bool addToQueue(const char* s) {

    // If the queue is full, return false
    if (queueIsFull()) return false;

    // If the queue is empty, set "first" and "last" to index 0
    if (queueIsEmpty()) {
        last = 0;
        first = 0;
    }

    // Copy the given string to the cell at "last"
    strcpy(lines[last], s);

    // Increment "last"
    last = (last + 1) % QUEUE_LENGTH;

    // Return true
    return true;   
}

char* peekFromQueue() {

    // Return the string at the cell at "first"
    return lines[first];
}

bool removeFromQueue() {

    // Return false if the queue is empty
    if (queueIsEmpty()) return false;

    // Increment "first"
    first = (first + 1) % QUEUE_LENGTH;

    // If "first" and "last" are now the same, mark the queue as empty
    if (first == last) {
        first = -1;
        last = -1;
    }

    // Return true
    return true;
}

void* producer(void* param) {

    unsigned id = *((unsigned*) param);

    while (!globalStopFlag) {

        printf("Producer #%d is waiting at the critical zone\n", id);

        // Activate mutex lock
        pthread_mutex_lock(&queueMutex);

        printf("Producer #%d has entered the critical zone\n", id);

        // If the queue is full, wait until it is not
        while (queueIsFull() && !globalStopFlag) {
            printf("Producer #%d is sleeping because the queue is full\n", id);
            pthread_cond_wait(&queueNotFullCond, &queueMutex);
            printf("Producer #%d is considering waking up\n", id);
        }

        // If any stop conditions have been encountered (including the global
        // stop flag), raise the global stop flag (if not already) and halt
        if (globalStopFlag || ferror(sourceFile) || ferror(destFile)) {
            globalStopFlag = true;
        }

        if (!globalStopFlag) {
            // Get the current line from the file
            unsigned i = 0;
            while (i < MAX_LINE_LENGTH - 1) {

                // Get the current character
                char c = fgetc(sourceFile);

                // Raise global stop flag and exit if the character is EOF
                if (c == EOF) {
                    globalStopFlag = true;
                    break;
                }

                // Add the character to the temporary buffer
                fileReadBuffer[i] = c;

                // Increment counter
                i += 1;

                // Exit if the added character was whitespace
                if (isspace(c)) break;
            }
            fileReadBuffer[i] = '\0';

            // Add the line to the queue
            addToQueue(fileReadBuffer);

            printf("Producer #%d added '%s' to the queue\n", id, fileReadBuffer);
        }

        // Deactivate mutex lock
        pthread_mutex_unlock(&queueMutex);

        // Send signal through condition variable
        pthread_cond_signal(&queueNotEmptyCond);

        sleep(PRODUCER_SLEEP_TIME);
    }

    printf("Producer #%d is shutting down\n", id);

    // Exit
    bool success = !ferror(sourceFile) && !ferror(destFile) && globalStopFlag;
    return success ? VOID_PTR_SUCCESS : VOID_PTR_FAILURE;
}

void* consumer(void* param) {

    unsigned id = *((unsigned*) param);

    while ((!globalStopFlag || !queueIsEmpty()) && !ferror(destFile)) {

        printf("Consumer #%d is waiting at the critical zone\n", id);

        // Activate mutex lock
        pthread_mutex_lock(&queueMutex);

        printf("Consumer #%d has entered the critical zone\n", id);

        // If the queue is empty, wait until it is not
        while (queueIsEmpty() && !globalStopFlag) {
            printf("Consumer #%d is sleeping because the queue is empty\n", id);
            pthread_cond_wait(&queueNotEmptyCond, &queueMutex);
            printf("Consumer #%d is considering waking up\n", id);
        }

        // If any stop conditions have been encountered (including the global
        // stop flag), raise the global stop flag (if not already) and halt
        if (globalStopFlag || ferror(sourceFile) || ferror(destFile)) {
            globalStopFlag = true;
        }

        if ((!globalStopFlag || !queueIsEmpty()) && !ferror(destFile)) {
            
            // Write the current line from the queue
            const char* line = peekFromQueue();
            for (const char* c = line; *c; ++c) {
                fputc(*c, destFile);
            }

            // Advance the queue
            removeFromQueue();

            printf("Consumer #%d removed '%s' from the queue\n", id, line);
        }

        // Deactivate mutex lock
        pthread_mutex_unlock(&queueMutex);

        // Send signal through condition variable
        pthread_cond_signal(&queueNotFullCond);

        sleep(CONSUMER_SLEEP_TIME);
    }

    printf("Consumer #%d is shutting down\n", id);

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

    // Initialise the mutex, halt and display error if failed
    if (pthread_mutex_init(&queueMutex, NULL)) {
        puts("Error: mutex could not be initialised");
        fclose(sourceFile);
        fclose(destFile);
        return EXIT_FAILURE;
    }

    // Initialise the first condition, halt and display error if failed
    if (pthread_cond_init(&queueNotEmptyCond, NULL)) {
        puts("Error: condition variable could not be initialised");
        fclose(sourceFile);
        fclose(destFile);
        pthread_mutex_destroy(&queueMutex);
        return EXIT_FAILURE;
    }

    // Initialise the second condition, halt and display error if failed
    if (pthread_cond_init(&queueNotFullCond, NULL)) {
        puts("Error: condition variable could not be initialised");
        fclose(sourceFile);
        fclose(destFile);
        pthread_mutex_destroy(&queueMutex);
        pthread_cond_destroy(&queueNotEmptyCond);
    }

    // Create and run n consumers
    pthread_t consumers[n];
    unsigned consumerIds[n];
    for (unsigned i = 0; i < n; ++i) {
        consumerIds[i] = i;
        pthread_create(&consumers[i], NULL, consumer, &consumerIds[i]);
    }

    // Create and run n producers
    pthread_t producers[n];
    unsigned producerIds[n];
    for (unsigned i = 0; i < n; ++i) {
        producerIds[i] = i;
        pthread_create(&producers[i], NULL, producer, &producerIds[i]);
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

    // Destroy the mutex
    pthread_mutex_destroy(&queueMutex);

    // Destroy the condition variables
    pthread_cond_destroy(&queueNotEmptyCond);
    pthread_cond_destroy(&queueNotFullCond);

    // Exit
    return EXIT_SUCCESS;
}