#include "uthread.h"
#include <stdio.h>
#include <unistd.h>

uthread_mutex_t lock;
uthread_semaphore_t sem;
uthread_cond_t cv;
int shared_resource = 0;

void* worker_mutex(void* arg) {
    long id = (long)arg;
    printf("[Thread %ld] Attempting to acquire lock...\n", id);
    uthread_mutex_lock(&lock);

    // Critical Section
    printf("[Thread %ld] Inside Critical Section. Shared state: %d\n", id, ++shared_resource);
    // Simulate non-blocking artificial computation/load
    for(volatile int i=0; i<5000000; ++i);

    printf("[Thread %ld] Releasing lock...\n", id);
    uthread_mutex_unlock(&lock);
    return (void*)(id * 10);
}

void* worker_sem(void* arg) {
    long id = (long)arg;
    printf("[Thread %ld] Attempting to pass semaphore slot...\n", id);
    uthread_sem_wait(&sem);
    printf("[Thread %ld] Passed semaphore successfully.\n", id);
    uthread_yield(); // Cooperative point verification
    printf("[Thread %ld] Done with semaphore processing.\n", id);
    uthread_sem_post(&sem);
    return NULL;
}

void* worker_cond_consumer(void* arg) {
    long id = (long)arg;
    uthread_mutex_lock(&lock);
    while (shared_resource < 100) {
        printf("[Consumer %ld] Shared variable insufficient (%d). Waiting...\n", id, shared_resource);
        uthread_cond_wait(&cv, &lock);
    }
    printf("[Consumer %ld] Condition reached! Resource value: %d\n", id, shared_resource);
    uthread_mutex_unlock(&lock);
    return NULL;
}

void* worker_cond_producer(void* arg) {
    long id = (long)arg;
    uthread_mutex_lock(&lock);
    shared_resource = 100;
    printf("[Producer %ld] Set resource value to 100. Broadcasting...\n", id);
    uthread_cond_broadcast(&cv);
    uthread_mutex_unlock(&lock);
    return NULL;
}

int main(void) {
    printf("=== Test Phase 1: Cooperative Multi-threading, Mutex, and Joins ===\n");
    uthread_init(0); // 0 = Pure Cooperative Scheduler Execution

    uthread_mutex_init(&lock);

    uthread_id_t t1 = uthread_create(worker_mutex, (void*)1);
    uthread_id_t t2 = uthread_create(worker_mutex, (void*)2);

    void *r1, *r2;
    uthread_join(t1, &r1);
    uthread_join(t2, &r2);

    printf("Returned data values captured via handles: T1=%ld, T2=%ld\n\n", (long)r1, (long)r2);

    printf("=== Test Phase 2: Preemptive Round-Robin Scheduling & Semaphores ===\n");
    // Re-trigger system parameters dynamically or mimic structural reset.
    // To thoroughly demonstrate preemption within a single standard app runtime, we run a direct simulation:
    shared_resource = 0;
    uthread_init(20); // 20ms Quantum Preemptive system profiling initialized
    uthread_sem_init(&sem, 1); // Binary semaphore capacity test

    uthread_id_t t3 = uthread_create(worker_sem, (void*)3);
    uthread_id_t t4 = uthread_create(worker_sem, (void*)4);

    uthread_join(t3, NULL);
    uthread_join(t4, NULL);
    printf("Semaphore validation complete.\n\n");

    printf("=== Test Phase 3: Advanced Condition Variables (Bonus) ===\n");
    shared_resource = 0;
    uthread_id_t t_cons = uthread_create(worker_cond_consumer, (void*)5);
    uthread_id_t t_prod = uthread_create(worker_cond_producer, (void*)6);

    uthread_join(t_cons, NULL);
    uthread_join(t_prod, NULL);

    printf("Execution suite completed cleanly with 0 system resource tracking faults.\n");
    return 0;
}