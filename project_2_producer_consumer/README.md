# Advanced Producer-Consumer System

## Overview
This project implements a multi-process, multi-threaded Producer-Consumer model in C11.
It utilizes POSIX Shared Memory, POSIX Semaphores, and a Process-Shared Pthread Mutex to facilitate perfectly synchronized Inter-Process Communication (IPC).

## Features Implemented
* **Multithreading & Multi-processing**: Distinct `producer` and `consumer` executables, each running 3 independent threads.
* **Bounded Priority Queue**: Items are extracted strictly based on their assigned priority. The buffer is bounded to 10 items.
* **Starvation Prevention (Aging)**: [BONUS] Items left in the queue incrementally increase in priority to ensure they are eventually processed.
* **Real-time Monitoring**: [BONUS] A dedicated monitor thread inside the consumer outputs the exact state of the buffer every 3 seconds.
* **Signal Handling & Valgrind Safety**: Uses `sem_timedwait` and `SIGINT` trapping to gracefully shut down threads, releasing all shared memory blocks and preventing zombie processes.

## Compilation
Ensure you are in the project root directory and run:
```bash
make