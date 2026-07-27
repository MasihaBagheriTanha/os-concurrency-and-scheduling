#include "buffer.h"
#include <string.h>

// Insert item while maintaining priority order (Descending)
void buffer_insert(SharedData *shm, Item item) {
    int pos = shm->count;

    // Find the correct position based on priority
    for (int i = 0; i < shm->count; i++) {
        if (item.priority > shm->buffer[i].priority) {
            pos = i;
            break;
        }
    }

    // Shift elements to make room
    for (int i = shm->count; i > pos; i--) {
        shm->buffer[i] = shm->buffer[i - 1];
    }

    shm->buffer[pos] = item;
    shm->count++;
}

// Extract the highest priority item (always at index 0)
Item buffer_extract(SharedData *shm) {
    Item item = shm->buffer[0];

    // Shift elements left to fill the gap
    for (int i = 1; i < shm->count; i++) {
        shm->buffer[i - 1] = shm->buffer[i];
    }
    shm->count--;
    return item;
}

// BONUS: Starvation Prevention (Aging)
void buffer_age_items(SharedData *shm) {
    bool sorting_needed = false;
    for (int i = 0; i < shm->count; i++) {
        shm->buffer[i].age++;
        // If an item waits for too long, bump its priority
        if (shm->buffer[i].age > 3) {
            shm->buffer[i].priority++;
            shm->buffer[i].age = 0; // Reset age after promotion
            sorting_needed = true;
        }
    }

    // Re-sort if any priorities changed due to aging (Simple Bubble Sort)
    if (sorting_needed) {
        for (int i = 0; i < shm->count - 1; i++) {
            for (int j = 0; j < shm->count - i - 1; j++) {
                if (shm->buffer[j].priority < shm->buffer[j + 1].priority) {
                    Item temp = shm->buffer[j];
                    shm->buffer[j] = shm->buffer[j + 1];
                    shm->buffer[j + 1] = temp;
                }
            }
        }
    }
}