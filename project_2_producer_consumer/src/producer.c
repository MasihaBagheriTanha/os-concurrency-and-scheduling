#include "ipc.h"
#include "buffer.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

volatile sig_atomic_t keep_running = 1;
SharedData *shm;
sem_t *sem_empty;
sem_t *sem_full;

void handle_signal(int sig) {
    (void)sig;
    keep_running = 0;
    printf("\n[PRODUCER] Caught signal, initiating graceful shutdown...\n");
}

void* producer_routine(void* arg) {
    int id = *((int*)arg);
    int item_counter = 0;

    while (keep_running) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += 1; // 1 second timeout

        // Timed wait allows threads to wake up and exit if keep_running goes false
        if (sem_timedwait(sem_empty, &ts) == 0) {
            Item new_item;
            new_item.id = ++item_counter;
            new_item.priority = rand() % 5; // Priorities 0 to 4
            new_item.age = 0;
            new_item.producer_id = id;

            pthread_mutex_lock(&shm->mutex);
            buffer_insert(shm, new_item);
            printf("[P%d] Produced Item %d (Priority: %d) | Buffer: %d/10\n", 
                    id, new_item.id, new_item.priority, shm->count);
            pthread_mutex_unlock(&shm->mutex);

            sem_post(sem_full);
            usleep(500000 + (rand() % 500000)); // Sleep 0.5s - 1s
        }
    }
    return NULL;
}

int main() {
    srand(time(NULL));
    signal(SIGINT, handle_signal);

    // Initialize IPC (Producer acts as creator)
    shm = ipc_init_shared_memory(true);
    sem_empty = ipc_get_semaphore(SEM_EMPTY, BUFFER_CAPACITY, true);
    sem_full = ipc_get_semaphore(SEM_FULL, 0, true);

    printf("Producer Process Started (PID: %d). Press Ctrl+C to exit.\n", getpid());

    pthread_t threads[3];
    int thread_ids[3] = {1, 2, 3};

    for (int i = 0; i < 3; i++) {
        pthread_create(&threads[i], NULL, producer_routine, &thread_ids[i]);
    }

    for (int i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }

    // Cleanup resources
    ipc_cleanup_semaphore(SEM_EMPTY, sem_empty, true);
    ipc_cleanup_semaphore(SEM_FULL, sem_full, true);
    ipc_cleanup_shared_memory(shm, true);

    printf("Producer Process Shutdown Complete.\n");
    return EXIT_SUCCESS;
}