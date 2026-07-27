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
    printf("\n[CONSUMER] Caught signal, initiating graceful shutdown...\n");
}

// BONUS: Real-Time Monitoring Thread
void* monitor_routine(void* arg) {
    (void)arg;
    while (keep_running) {
        pthread_mutex_lock(&shm->mutex);
        printf("\n--- [MONITOR] Buffer Status: %d/10 ---\n", shm->count);
        for (int i = 0; i < shm->count; i++) {
            printf("  Slot %d: Prio: %d | Age: %d | From Prod: %d\n",
                   i, shm->buffer[i].priority, shm->buffer[i].age, shm->buffer[i].producer_id);
        }
        printf("--------------------------------------\n\n");
        pthread_mutex_unlock(&shm->mutex);
        sleep(3); // Log every 3 seconds
    }
    return NULL;
}

void* consumer_routine(void* arg) {
    int id = *((int*)arg);

    while (keep_running) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += 1; // 1 second timeout for safe termination

        if (sem_timedwait(sem_full, &ts) == 0) {
            pthread_mutex_lock(&shm->mutex);

            // Apply aging before extracting to prevent starvation
            buffer_age_items(shm);

            Item item = buffer_extract(shm);
            printf("[C%d] Consumed Item %d (Priority: %d) from Prod %d | Buffer: %d/10\n",
                   id, item.id, item.priority, item.producer_id, shm->count);

            pthread_mutex_unlock(&shm->mutex);
            sem_post(sem_empty);

            usleep(800000 + (rand() % 500000)); // Sleep 0.8s - 1.3s
        }
    }
    return NULL;
}

int main() {
    srand(time(NULL) ^ getpid());
    signal(SIGINT, handle_signal);

    // Attach to existing IPC (Consumer acts as user)
    shm = ipc_init_shared_memory(false);
    sem_empty = ipc_get_semaphore(SEM_EMPTY, BUFFER_CAPACITY, false);
    sem_full = ipc_get_semaphore(SEM_FULL, 0, false);

    printf("Consumer Process Started (PID: %d). Press Ctrl+C to exit.\n", getpid());

    pthread_t monitor_thread;
    pthread_create(&monitor_thread, NULL, monitor_routine, NULL);

    pthread_t threads[3];
    int thread_ids[3] = {1, 2, 3};

    for (int i = 0; i < 3; i++) {
        pthread_create(&threads[i], NULL, consumer_routine, &thread_ids[i]);
    }

    // Wait for shutdown
    pthread_join(monitor_thread, NULL);
    for (int i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }

    // Cleanup resources
    ipc_cleanup_semaphore(SEM_EMPTY, sem_empty, false);
    ipc_cleanup_semaphore(SEM_FULL, sem_full, false);
    ipc_cleanup_shared_memory(shm, false);

    printf("Consumer Process Shutdown Complete.\n");
    return EXIT_SUCCESS;
}