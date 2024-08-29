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

// Structs
typedef struct {
    FILE* f;    // pointer to input OR output file
    unsigned n; // id of thread (for print output)
} thread_args_t;

// Constants
const static char* USAGE_STR =
    "Usage: mscopier <n> <source_file> <destination_file>";

const static int SUCCESS_CONSTANT = 0;
const static int FAILURE_CONSTANT = 1;

// Global Variables
static pthread_mutex_t queueMutex;
static pthread_cond_t queueNotEmptyCond;
static pthread_cond_t queueNotFullCond;

static char fileReadBuffer[MAX_LINE_LENGTH]; // protected by queueMutex

static char lines[QUEUE_LENGTH][MAX_LINE_LENGTH]; // protected by queueMutex
static int first = -1;  // First is where the next item IS
static int last = -1;   // Last is where the next item WILL BE INSERTED

static bool globalStopFlag = false;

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
 * addToQueue() will result in a SUCCESSFUL operation.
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
 * peekFromQueue() or removeFromQueue() will result in FAILED operations.
 */
bool queueIsEmpty() {

    // If there is no "last" string, then the queue is empty
    return (last == -1);
}

/*
 * For a given string, adds a copy of the string to the end of the queue.
 * 
 * Returns TRUE if the operation was successful and FALSE if the operation
 * failed.
 * 
 * The operation will fail if there is no remaining space in the queue, or if
 * the given string is null.
 */
bool addToQueue(const char* s) {

    // If the given string is null, return false
    if (s == NULL) return false;

    // If the queue is full, return false
    if (queueIsFull()) return false;

    // If the queue is empty, set "first" and "last" to index 0
    if (queueIsEmpty()) {
        last = 0;
        first = 0;
    }

    // Copy the given string to the cell at "last"
    strncpy(lines[last], s, QUEUE_LENGTH);

    // Increment "last"
    last = (last + 1) % QUEUE_LENGTH;

    // Return true
    return true;   
}

/*
 * Returns a pointer to the oldest item in the queue, or NULL if there are no
 * items in the queue.
 */
char* peekFromQueue() {

    // Return null if the queue is empty
    if (queueIsEmpty()) return NULL;

    // Return the string at the cell at "first"
    return lines[first];
}

/*
 * Removes the oldest item in the queue.
 * 
 * Returns TRUE if the operation was successful and FALSE if the operation
 * failed.
 * 
 * The operation will fail if there are no items in the queue.
 */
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

/*
 * PRODUCER THREAD:
 * 
 * For a given file pointer and number, this method reads strings from the file
 * and places them in the queue in static memory. It logs to the console what it
 * is doing, using its number to identify itself.
 * 
 * It continues until the stop flag in static memory is raised. The producer
 * itself can raise it once it encounters EOF or a file-reading error, informing
 * the consumer threads that although they may continue, no more content will be
 * added to the queue.
 * 
 * When extracting strings from the file, producers extract greedily until they
 * encounter whitespace or reach the MAX_LINE_LENGTH. The string they send to
 * the queue includes the whitespace that stopped them, if applicable.
 * 
 * If the queue is full, they sleep until signalled by a consumer thread that it
 * is no longer full.
 * 
 * After they have finished sending a string to the buffer, they wake one
 * consumer thread that is sleeping due to the queue being empty, if applicable.
 */
void* producer(void* param) {

    // Parse argument to struct
    thread_args_t* threadArgs = (thread_args_t*) param;

    // Get variables from struct
    unsigned id = threadArgs->n;
    FILE* sourceFile = threadArgs->f;

    while (!globalStopFlag) {

        // Log the thread waiting at the critical zone
        printf("Producer #%d is waiting at the critical zone\n\n", id);

        // Activate mutex lock
        pthread_mutex_lock(&queueMutex);

        // Log the thread entering the critical zone
        printf("Producer #%d has entered the critical zone\n\n", id);

        // If the queue is full, wait until it is not
        while (queueIsFull() && !globalStopFlag) {

            // Log the thread sleeping
            printf("Producer #%d is sleeping because queue is full\n\n", id);

            // Wait for the appropriate condition to continue
            pthread_cond_wait(&queueNotFullCond, &queueMutex);
        }

        // If an error has been detected reading from the source file, raise the
        // global stop flag
        if (ferror(sourceFile)) globalStopFlag = true;

        // Proceed with operation only if global stop flag has not been raised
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

            // Log the thread adding the line to the queue
            printf("Producer #%d added '%s' to queue\n\n", id, fileReadBuffer);
        }

        // Deactivate mutex lock
        pthread_mutex_unlock(&queueMutex);

        // Send signal through condition variable
        pthread_cond_signal(&queueNotEmptyCond);

        // Sleep for the defined amount of time
        sleep(PRODUCER_SLEEP_TIME);
    }

    // Log termination of thread
    printf("Producer #%d is shutting down\n\n", id);

    // Exit
    bool success = !ferror(sourceFile);
    return success ? VOID_PTR_SUCCESS : VOID_PTR_FAILURE;
}

/*
 * CONSUMER THREAD:
 * 
 * For a given file pointer and number, this method reads strings from the queue
 * in static memory and sends them to the file. It logs to the console what it
 * is doing, using its number to identify itself.
 * 
 * It continues until either:
 * - The stop flag in static memory is raised AND the queue becomes empty
 * - A file-writing error is encountered.
 * 
 * The consumer itself can raise the stop flag if it encounters a file-writing
 * error, informing producer threads that there is no reason to continue.
 * 
 * If the queue is empty, they sleep until signalled by a producer thread that
 * it is no longer empty.
 * 
 * After they have finished extracting a string from the buffer, they wake one
 * producer thread that is sleeping due to the queue being full, if applicable.
 */
void* consumer(void* param) {

    // Parse argument to struct
    thread_args_t* threadArgs = (thread_args_t*) param;

    // Get variables from struct
    unsigned id = threadArgs->n;
    FILE* destFile = threadArgs->f;

    while ((!globalStopFlag || !queueIsEmpty()) && !ferror(destFile)) {

        // Log the thread waiting at the critical zone
        printf("Consumer #%d is waiting at the critical zone\n\n", id);

        // Activate mutex lock
        pthread_mutex_lock(&queueMutex);

        // Log the thread entering the critical zone
        printf("Consumer #%d has entered the critical zone\n\n", id);

        // If the queue is empty, wait until it is not
        while (queueIsEmpty() && !globalStopFlag) {

            // Log the consumer sleeping
            printf("Consumer #%d is sleeping because queue is empty\n\n", id);

            // Wait for the appropriate condition to continue
            pthread_cond_wait(&queueNotEmptyCond, &queueMutex);
        }

        // If an error has been detected writing to the source file, raise the
        // global stop flag
        if (ferror(destFile)) globalStopFlag = true;

        // Proceed with operation only if there are still items to extract, but
        // not if the destination file cannot be written to
        if (!queueIsEmpty() && !ferror(destFile)) {
            
            // Read the current line from the queue
            const char* line = peekFromQueue();
            for (const char* c = line; *c; ++c) {
                fputc(*c, destFile);
            }

            // Advance the queue
            removeFromQueue();

            // Log the thread removing a line from the queue
            printf("Consumer #%d removed '%s' from queue\n\n", id, line);
        }

        // Deactivate mutex lock
        pthread_mutex_unlock(&queueMutex);

        // Send signal through condition variable
        pthread_cond_signal(&queueNotFullCond);

        // Sleep for the defined amount of time
        sleep(CONSUMER_SLEEP_TIME);
    }

    // Log termination of thread
    printf("Consumer #%d is shutting down\n\n", id);

    // Exit
    bool success = !ferror(destFile);
    return success ? VOID_PTR_SUCCESS : VOID_PTR_FAILURE;
}

int main(int argc, char** argv) {

    // Print newline
    puts("");

    // Halt and display error if there are not three arguments
    if (argc != 4) {
        puts(USAGE_STR);
        puts("Incorrect amount of args\n");
        return EXIT_FAILURE;
    }

    // Halt and display error if the first argument has a non-numeric character
    for (char* c = argv[1]; *c; ++c) {
        if (!isdigit(*c)) {
            puts(USAGE_STR);
            puts("First arg not a valid number\n");
            return EXIT_FAILURE;
        }
    }

    // Parse the first argument to an int
    unsigned n = atoi(argv[1]);

    // Halt and display error if the first argument is out of bounds
    if (n < MIN_N || n > MAX_N || strlen(argv[1]) > MAX_CHARS_N) {
        puts(USAGE_STR);
        puts("First arg out of bounds\n");
        return EXIT_FAILURE;
    }

    // Open the source file
    FILE* sourceFile = fopen(argv[2], "r");

    // Halt and display error if the source file cannot be accessed
    if (!sourceFile) {
        printf("Error: could not access %s\n\n", argv[2]);
        return EXIT_FAILURE;
    }

    // Open the destination file
    FILE* destFile = fopen(argv[3], "w");

    // Halt and display error if the destination file cannot be accessed
    if (!destFile) {
        printf("Error: could not access %s\n\n", argv[3]);
        fclose(sourceFile);
        return EXIT_FAILURE;
    }

    // Initialise the mutex, halt and display error if failed
    if (pthread_mutex_init(&queueMutex, NULL)) {
        puts("Error: mutex could not be initialised\n");
        fclose(sourceFile);
        fclose(destFile);
        return EXIT_FAILURE;
    }

    // Initialise the first condition, halt and display error if failed
    if (pthread_cond_init(&queueNotEmptyCond, NULL)) {
        puts("Error: condition variable could not be initialised\n");
        fclose(sourceFile);
        fclose(destFile);
        pthread_mutex_destroy(&queueMutex);
        return EXIT_FAILURE;
    }

    // Initialise the second condition, halt and display error if failed
    if (pthread_cond_init(&queueNotFullCond, NULL)) {
        puts("Error: condition variable could not be initialised\n");
        fclose(sourceFile);
        fclose(destFile);
        pthread_mutex_destroy(&queueMutex);
        pthread_cond_destroy(&queueNotEmptyCond);
        return EXIT_FAILURE;
    }

    // Create and run n consumers
    pthread_t consumers[n];
    thread_args_t consumerArgs[n];
    for (unsigned i = 0; i < n; ++i) {
        
        // Construct the arguments for the consumer pthread
        consumerArgs[i].f = destFile;
        consumerArgs[i].n = i + 1;

        // Run the consumer pthread with the arguments
        pthread_create(&consumers[i], NULL, consumer, &consumerArgs[i]);
    }

    // Create and run n producers
    pthread_t producers[n];
    thread_args_t producerArgs[n];
    for (unsigned i = 0; i < n; ++i) {
        
        // Construct the arguments for the producer pthread
        producerArgs[i].f = sourceFile;
        producerArgs[i].n = i + 1;

        // Run the producer pthread with the arguments
        pthread_create(&producers[i], NULL, producer, &producerArgs[i]);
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