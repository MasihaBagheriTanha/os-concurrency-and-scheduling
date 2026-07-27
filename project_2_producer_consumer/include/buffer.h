#ifndef BUFFER_H
#define BUFFER_H

#include <pthread.h>
#include <stdbool.h>

#define BUFFER_CAPACITY 10

// Data structure for the items produced
typedef struct {
    int id;
    int priority;    // Higher number = higher priority
    int age;         // Used for starvation prevention (Bonus)
    int producer_id;
} Item;

// Shared Memory block containing the mutex and the buffer
typedef struct {
    pthread_mutex_t mutex;           // Process-shared mutex
    Item buffer[BUFFER_CAPACITY];    // Priority Queue Array
    int count;                       // Current number of items
} SharedData;

// Buffer operations
void buffer_insert(SharedData *shm, Item item);
Item buffer_extract(SharedData *shm);
void buffer_age_items(SharedData *shm); // Bonus: Starvation Prevention

#endif // BUFFER_H