# CPU Scheduler Simulator

## Description
This project is a CPU scheduling simulator written in C. It supports First-Come First-Served (FCFS), Shortest Job First (SJF), Shortest Remaining Time First (SRTF), Round Robin (RR), and Priority Scheduling. It also includes bonus implementations of Multilevel Queue (MLQ) and Priority Scheduling with Aging, outputting a dynamic, ANSI-colored graphical Gantt chart.

## Prerequisites
- GCC Compiler
- A Linux environment (or WSL on Windows)

## Compilation
To compile the project, navigate to the project directory and run:
`make`

## Execution
Run the compiled executable:
`./scheduler_sim`

An interactive menu will guide you to either load from an `input.txt` file (formatted as `PID,Arrival,Burst,Priority`) or enter process details manually.

## Cleanup
To remove compiled object files and the executable:
`make clean`