#ifndef UTHREAD_H
#define UTHREAD_H

#include <ucontext.h>
#include <sys/time.h>

#define STACK_SIZE (64 * 1024)

// Thread states as requested by the specification
typedef enum {
    UTHREAD_NEW,
    UTHREAD_READY,
    UTHREAD_RUNNING,
    UTHREAD_BLOCKED,
    UTHREAD_TERMINATED
} uthread_state_t;

typedef int uthread_id_t;

// Thread Control Block (TCB)
typedef struct uthread_tcb {
    uthread_id_t tid;
    ucontext_t context;
    void *stack;
    uthread_state_t state;
    void *(*func)(void*);
    void *arg;
    void *retval;
    struct uthread_tcb *joiner; // Thread waiting for this thread to terminate
    struct uthread_tcb *next;   // Queue linkage pointer

    // Performance Metrics
    double start_time_ms;
    unsigned long blocked_count;
} uthread_tcb;

// Queue Structure
typedef struct {
    uthread_tcb *head;
    uthread_tcb *tail;
} uthread_queue_t;

// Mutex Synchronization Primitive
typedef struct {
    int locked;
    uthread_tcb *owner;
    uthread_queue_t wait_queue;
} uthread_mutex_t;

// Semaphore Synchronization Primitive
typedef struct {
    int value;
    uthread_queue_t wait_queue;
} uthread_semaphore_t;

// Condition Variable Synchronization Primitive (Bonus Feature)
typedef struct {
    uthread_queue_t wait_queue;
} uthread_cond_t;

// Public Library Interface
void uthread_init(int quantum_ms);
uthread_id_t uthread_create(void *(*func)(void*), void *arg);
void uthread_yield(void);
void uthread_exit(void *retval);
int uthread_join(uthread_id_t tid, void **retval);

// Synchronization Interfaces
void uthread_mutex_init(uthread_mutex_t *mutex);
void uthread_mutex_lock(uthread_mutex_t *mutex);
void uthread_mutex_unlock(uthread_mutex_t *mutex);

void uthread_sem_init(uthread_semaphore_t *sem, int initial_value);
void uthread_sem_wait(uthread_semaphore_t *sem);
void uthread_sem_post(uthread_semaphore_t *sem);

void uthread_cond_init(uthread_cond_t *cond);
void uthread_cond_wait(uthread_cond_t *cond, uthread_mutex_t *mutex);
void uthread_cond_signal(uthread_cond_t *cond);
void uthread_cond_broadcast(uthread_cond_t *cond);

// Utility Analytics Function
double uthread_get_time_ms(void);

#endif // UTHREAD_H