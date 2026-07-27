# User-Level Thread Library (uthread)

A user-space multi-threading library implemented in C for Linux. This library manages thread creation, life-cycle tracking, round-robin scheduling (both cooperative and preemptive), and synchronization entirely within user space without using `pthread`.

---

## 📂 Project Structure

* `uthread.h` - Public interface, TCB layout, and primitive definitions.
* `uthread.c` - Core runtime, context-switching logic, and primitives.
* `main.c` - Automated test suites demonstrating scheduling and locks.
* `Makefile` - Build management file.

---

## 🛠️ Compilation and Execution

### 1. Compile the Library
To compile the source code and build the test executable (`uthread_demo`), open your terminal in the project directory and run:
```bash
make