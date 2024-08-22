#include <stdbool.h>
#include <stdlib.h>
#include <pthread.h>

#define VOID_PTR_SUCCESS ((void*) &SUCCESS_CONSTANT)
// #define VOID_PTR_FAILURE ((void*) &FAILURE_CONSTANT)

#define QUEUE_LENGTH 20

#define MIN_N 2
#define MAX_N 10
#define MAX_CHARS_N 2

// Constants
const static char* USAGE_STR =
    "Usage: mscopier <n> <source_file> <destination_file>";

const static int SUCCESS_CONSTANT = 0;
// const static int FAILURE_CONSTANT = 1;

static pthread_mutex_t queueMutex = PTHREAD_MUTEX_INITIALIZER;

// Global Variables
static char* lines[QUEUE_LENGTH];
static unsigned short first = 0;
static unsigned short last = 0;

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

int removeFromQueue() {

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
    return VOID_PTR_SUCCESS;
}

void* consumer() {
    return VOID_PTR_SUCCESS;
}

int main(int argc, char** argv) {

    // Halt and display error if there are not three arguments
    if (argc != 4) {
        puts(USAGE_STR);
        puts("Too many args");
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
        pthread_join(&producers[i], NULL);
    }

    // Join all consumer threads
    for (unsigned i = 0; i < n; ++i) {
        pthread_join(&consumers[i], NULL);
    }

    // Exit
    return EXIT_SUCCESS;
}