#ifndef IPC_H
#define IPC_H

#include "buffer.h"
#include <semaphore.h>
#include <stdbool.h>

#define SHM_NAME "/os_shm_buffer_proj2"
#define SEM_EMPTY "/os_sem_empty_proj2"
#define SEM_FULL "/os_sem_full_proj2"

// IPC initialization and cleanup definitions
SharedData* ipc_init_shared_memory(bool is_creator);
void ipc_cleanup_shared_memory(SharedData *shm, bool is_creator);

sem_t* ipc_get_semaphore(const char *name, int initial_value, bool is_creator);
void ipc_cleanup_semaphore(const char *name, sem_t *sem, bool is_creator);

#endif // IPC_H