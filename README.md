# Operating Systems: Concurrency, Scheduling, & User-Level Threads

A comprehensive C-based systems programming suite covering CPU scheduling algorithms, inter-process communication (IPC) with thread synchronization, and a custom user-level multithreading library.

## 📌 Suite Overview

* **Project 1 — CPU Scheduler Simulator:** Simulation of core operating system process scheduling algorithms (FCFS, SJF, Priority, Round Robin) to analyze wait times, turnaround times, and CPU utilization.
* **Project 2 — Producer-Consumer & Synchronization Primitives:** Advanced multi-threaded inter-process communication using mutex locks, semaphores, and priority scheduling mechanics with aging logic.
* **Project 3 — User-Level Multithreading Library (`uthread`):** Lightweight user-space context switching library implementing cooperative multithreading, thread state lifecycle management, mutexes, and scheduling queues.

## 🛠 Tech Stack & Environment

* **Language:** C (C11 standard)
* **Build System:** GNU Make (`Makefile`)
* **IDE / Toolchain:** CLion / GCC / POSIX Threads (`pthreads`)
* **Concepts:** User-Level Context Switching, Concurrency, Semaphores, Mutexes, IPC, CPU Scheduling Mechanics

## 📁 Repository Structure

```text
.
├── project_1_cpu_scheduler/      # CPU Scheduler simulation engine
├── project_2_producer_consumer/  # Multi-threaded IPC & synchronization
├── project_3_user_threads/       # Custom user-level multithreading library
└── docs/                         # Assignment specifications & detailed PDF reports