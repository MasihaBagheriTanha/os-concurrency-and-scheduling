#include "ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

SharedData* ipc_init_shared_memory(bool is_creator) {
    int shm_fd;
    if (is_creator) {
        // Unlink first just in case a previous run crashed
        shm_unlink(SHM_NAME);
        shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
        ftruncate(shm_fd, sizeof(SharedData));
    } else {
        shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
    }

    if (shm_fd == -1) {
        perror("shm_open failed");
        exit(EXIT_FAILURE);
    }

    SharedData *shm = mmap(0, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm == MAP_FAILED) {
        perror("mmap failed");
        exit(EXIT_FAILURE);
    }

    if (is_creator) {
        shm->count = 0;
        // Initialize process-shared mutex
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
        pthread_mutex_init(&shm->mutex, &attr);
        pthread_mutexattr_destroy(&attr);
    }

    return shm;
}

void ipc_cleanup_shared_memory(SharedData *shm, bool is_creator) {
    if (is_creator) {
        pthread_mutex_destroy(&shm->mutex);
    }
    munmap(shm, sizeof(SharedData));
    if (is_creator) {
        shm_unlink(SHM_NAME);
    }
}

sem_t* ipc_get_semaphore(const char *name, int initial_value, bool is_creator) {
    sem_t *sem;
    if (is_creator) {
        sem_unlink(name);
        sem = sem_open(name, O_CREAT, 0666, initial_value);
    } else {
        sem = sem_open(name, 0);
    }

    if (sem == SEM_FAILED) {
        perror("sem_open failed");
        exit(EXIT_FAILURE);
    }
    return sem;
}

void ipc_cleanup_semaphore(const char *name, sem_t *sem, bool is_creator) {
    sem_close(sem);
    if (is_creator) {
        sem_unlink(name);
    }
}