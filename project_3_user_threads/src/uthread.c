#define _GNU_SOURCE
#include "uthread.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <signal.h>

// Global Library Context Runtime
static struct timeval start_tv;
static uthread_tcb main_tcb;
static uthread_tcb *current_thread = NULL;
static uthread_id_t next_tid = 1;
static sigset_t vtalrm_mask;

// System-wide queues
static uthread_queue_t ready_queue = {NULL, NULL};
static uthread_queue_t all_threads = {NULL, NULL};

// Forward internal declarations
static void disable_preemption(void);
static void enable_preemption(void);
static void schedule(void);
static void log_event(const char *fmt, ...);

// Queue helper functions
static void enqueue(uthread_queue_t *q, uthread_tcb *thread) {
    thread->next = NULL;
    if (!q->head) {
        q->head = q->tail = thread;
    } else {
        q->tail->next = thread;
        q->tail = thread;
    }
}

static uthread_tcb* dequeue(uthread_queue_t *q) {
    if (!q->head) return NULL;
    uthread_tcb *thread = q->head;
    q->head = q->head->next;
    if (!q->head) q->tail = NULL;
    thread->next = NULL;
    return thread;
}

double uthread_get_time_ms(void) {
    struct timeval now;
    gettimeofday(&now, NULL);
    return (now.tv_sec - start_tv.tv_sec) * 1000.0 + (now.tv_usec - start_tv.tv_usec) / 1000.0;
}

static void log_event(const char *fmt, ...) {
    printf("[%10.3f ms] ", uthread_get_time_ms());
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    printf("\n");
    fflush(stdout);
}

static void disable_preemption(void) {
    sigprocmask(SIG_BLOCK, &vtalrm_mask, NULL);
}

static void enable_preemption(void) {
    sigprocmask(SIG_UNBLOCK, &vtalrm_mask, NULL);
}

// Preemptive Timer Signal Handler
static void timer_handler(int signum) {
    (void)signum;
    // Direct execution switch mapping safely from the interrupted runtime block
    uthread_yield();
}

// Context wrapper architecture protecting context return pipelines
static void uthread_bootstrap(void) {
    enable_preemption();
    void *retval = current_thread->func(current_thread->arg);
    uthread_exit(retval);
}

void uthread_init(int quantum_ms) {
    gettimeofday(&start_tv, NULL);
    sigemptyset(&vtalrm_mask);
    sigaddset(&vtalrm_mask, SIGVTALRM);

    // Bootstrap host system context into a managed Main TCB node
    main_tcb.tid = 0;
    main_tcb.state = UTHREAD_RUNNING;
    main_tcb.stack = NULL;
    main_tcb.joiner = NULL;
    main_tcb.start_time_ms = uthread_get_time_ms();
    main_tcb.blocked_count = 0;
    current_thread = &main_tcb;
    
    enqueue(&all_threads, &main_tcb);
    log_event("T0 -> RUNNING (Main initialized)");

    // Conditional setup of Preemptive Engine if quantum configured
    if (quantum_ms > 0) {
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = timer_handler;
        sa.sa_flags = SA_RESTART;
        sigemptyset(&sa.sa_mask);
        sigaction(SIGVTALRM, &sa, NULL);

        struct itimerval timer;
        timer.it_interval.tv_sec = 0;
        timer.it_interval.tv_usec = quantum_ms * 1000;
        timer.it_value.tv_sec = 0;
        timer.it_value.tv_usec = quantum_ms * 1000;
        setitimer(ITIMER_VIRTUAL, &timer, NULL);
        log_event("Preemptive system activated. Quantum = %d ms.", quantum_ms);
    } else {
        log_event("Cooperative system activated (No Preemptive hardware timer).");
    }
}

uthread_id_t uthread_create(void *(*func)(void*), void *arg) {
    disable_preemption();

    uthread_tcb *tcb = (uthread_tcb *)malloc(sizeof(uthread_tcb));
    tcb->tid = next_tid++;
    tcb->stack = malloc(STACK_SIZE);
    tcb->state = UTHREAD_NEW;
    tcb->func = func;
    tcb->arg = arg;
    tcb->retval = NULL;
    tcb->joiner = NULL;
    tcb->start_time_ms = uthread_get_time_ms();
    tcb->blocked_count = 0;

    log_event("T%d status initialized to NEW", tcb->tid);

    getcontext(&tcb->context);
    tcb->context.uc_stack.ss_sp = tcb->stack;
    tcb->context.uc_stack.ss_size = STACK_SIZE;
    tcb->context.uc_stack.ss_flags = 0;
    tcb->context.uc_link = NULL;
    
    makecontext(&tcb->context, uthread_bootstrap, 0);

    tcb->state = UTHREAD_READY;
    log_event("T%d -> READY", tcb->tid);
    enqueue(&ready_queue, tcb);
    enqueue(&all_threads, tcb);

    enable_preemption();
    return tcb->tid;
}

void uthread_yield(void) {
    disable_preemption();
    log_event("Yielding requested by current thread T%d", current_thread->tid);
    if (current_thread->state == UTHREAD_RUNNING) {
        current_thread->state = UTHREAD_READY;
        log_event("T%d -> READY", current_thread->tid);
        enqueue(&ready_queue, current_thread);
    }
    schedule();
    enable_preemption();
}

void uthread_exit(void *retval) {
    disable_preemption();
    current_thread->state = UTHREAD_TERMINATED;
    current_thread->retval = retval;
    log_event("T%d -> TERMINATED", current_thread->tid);

    if (current_thread->joiner) {
        current_thread->joiner->state = UTHREAD_READY;
        log_event("T%d -> READY (Unblocked via join completion)", current_thread->joiner->tid);
        enqueue(&ready_queue, current_thread->joiner);
    }

    schedule();
    // Safety exit sequence fallback point
    enable_preemption();
    exit(0); 
}

int uthread_join(uthread_id_t tid, void **retval) {
    disable_preemption();
    uthread_tcb *target = all_threads.head;
    while (target) {
        if (target->tid == tid) break;
        target = target->next;
    }

    if (!target) {
        enable_preemption();
        return -1; // Thread not found
    }

    if (target->state != UTHREAD_TERMINATED) {
        if (target->joiner != NULL) {
            enable_preemption();
            return -1; // Limit context to single joiner execution path
        }
        current_thread->state = UTHREAD_BLOCKED;
        current_thread->blocked_count++;
        target->joiner = current_thread;
        log_event("T%d -> BLOCKED waiting on completion of T%d", current_thread->tid, tid);
        schedule();
    }

    if (retval) {
        *retval = target->retval;
    }
    enable_preemption();
    return 0;
}

static void schedule(void) {
    uthread_tcb *prev = current_thread;
    uthread_tcb *next = dequeue(&ready_queue);

    if (!next) {
        if (prev->state == UTHREAD_RUNNING) {
            // Keep executing the current execution sequence uninterrupted
            return;
        }
        // If there are no ready threads and the active state is dead or blocked, find remaining threads
        int tasks_alive = 0;
        uthread_tcb *curr = all_threads.head;
        while (curr) {
            if (curr->state != UTHREAD_TERMINATED && curr->tid != 0) {
                tasks_alive = 1;
                break;
            }
            curr = curr->next;
        }
        if (!tasks_alive) {
            log_event("All threads finished processing. Control returned to safe systemic baseline.");
            exit(0);
        }
        log_event("Deadlock condition/System Stall detected! No ready execution path found.");
        exit(1);
    }

    current_thread = next;
    current_thread->state = UTHREAD_RUNNING;
    log_event("context switch: T%d -> T%d", prev->tid, next->tid);
    swapcontext(&prev->context, &next->context);
}

// Mutex Implementations
void uthread_mutex_init(uthread_mutex_t *mutex) {
    mutex->locked = 0;
    mutex->owner = NULL;
    mutex->wait_queue.head = mutex->wait_queue.tail = NULL;
}

void uthread_mutex_lock(uthread_mutex_t *mutex) {
    disable_preemption();
    if (!mutex->locked) {
        mutex->locked = 1;
        mutex->owner = current_thread;
    } else {
        log_event("mutex %p contended by T%d", (void*)mutex, current_thread->tid);
        current_thread->state = UTHREAD_BLOCKED;
        current_thread->blocked_count++;
        enqueue(&mutex->wait_queue, current_thread);
        schedule();
    }
    enable_preemption();
}

void uthread_mutex_unlock(uthread_mutex_t *mutex) {
    disable_preemption();
    if (mutex->owner != current_thread) {
        enable_preemption();
        return;
    }
    uthread_tcb *waiter = dequeue(&mutex->wait_queue);
    if (waiter) {
        mutex->owner = waiter;
        waiter->state = UTHREAD_READY;
        log_event("T%d -> READY (Acquired unlocked Mutex %p)", waiter->tid, (void*)mutex);
        enqueue(&ready_queue, waiter);
    } else {
        mutex->locked = 0;
        mutex->owner = NULL;
    }
    enable_preemption();
}

// Semaphore Implementations
void uthread_sem_init(uthread_semaphore_t *sem, int initial_value) {
    sem->value = initial_value;
    sem->wait_queue.head = sem->wait_queue.tail = NULL;
}

void uthread_sem_wait(uthread_semaphore_t *sem) {
    disable_preemption();
    sem->value--;
    if (sem->value < 0) {
        current_thread->state = UTHREAD_BLOCKED;
        current_thread->blocked_count++;
        log_event("T%d -> BLOCKED on Semaphore (%d)", current_thread->tid, sem->value);
        enqueue(&sem->wait_queue, current_thread);
        schedule();
    }
    enable_preemption();
}

void uthread_sem_post(uthread_semaphore_t *sem) {
    disable_preemption();
    sem->value++;
    if (sem->value <= 0) {
        uthread_tcb *waiter = dequeue(&sem->wait_queue);
        if (waiter) {
            waiter->state = UTHREAD_READY;
            log_event("T%d -> READY (Released from Semaphore)", waiter->tid);
            enqueue(&ready_queue, waiter);
        }
    }
    enable_preemption();
}

// Condition Variable Implementations
void uthread_cond_init(uthread_cond_t *cond) {
    cond->wait_queue.head = cond->wait_queue.tail = NULL;
}

void uthread_cond_wait(uthread_cond_t *cond, uthread_mutex_t *mutex) {
    disable_preemption();
    // Drop execution ownership lock state safely
    uthread_mutex_unlock(mutex);
    
    disable_preemption();
    current_thread->state = UTHREAD_BLOCKED;
    current_thread->blocked_count++;
    log_event("T%d -> BLOCKED on Condition Variable", current_thread->tid);
    enqueue(&cond->wait_queue, current_thread);
    schedule();
    enable_preemption();
    
    // Attempt re-entry lock capture upon activation
    uthread_mutex_lock(mutex);
}

void uthread_cond_signal(uthread_cond_t *cond) {
    disable_preemption();
    uthread_tcb *waiter = dequeue(&cond->wait_queue);
    if (waiter) {
        waiter->state = UTHREAD_READY;
        log_event("T%d -> READY (Signaled via Condition Variable)", waiter->tid);
        enqueue(&ready_queue, waiter);
    }
    enable_preemption();
}

void uthread_cond_broadcast(uthread_cond_t *cond) {
    disable_preemption();
    uthread_tcb *waiter;
    while ((waiter = dequeue(&cond->wait_queue)) != NULL) {
        waiter->state = UTHREAD_READY;
        log_event("T%d -> READY (Broadcasted via Condition Variable)", waiter->tid);
        enqueue(&ready_queue, waiter);
    }
    enable_preemption();
}