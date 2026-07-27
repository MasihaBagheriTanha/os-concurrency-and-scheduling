#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdbool.h>

// Structure to hold process information
typedef struct {
    int pid;
    int arrival_time;
    int burst_time;
    int priority;

    // Calculated & tracking variables
    int remaining_time;
    int first_execution_time;
    int completion_time;
    int waiting_time;
    int turnaround_time;
    int response_time;
    bool is_completed;

    // Bonus Features Variables
    int current_priority; // Used for Aging
    int wait_ticks;       // Used for Aging
    int queue_level;      // Used for Multilevel Queue (1 = High, 2 = Low)
} Process;

// Structure for Gantt Chart segments
typedef struct {
    int pid; // -1 represents idle CPU time
    int start_time;
    int end_time;
} GanttSegment;

// Core functions
void reset_processes(Process* processes, int n);
void print_metrics(Process* processes, int n);
void print_graphical_gantt_chart(GanttSegment* chart, int count);

// Standard Scheduling Algorithms
void execute_fcfs(Process* processes, int n);
void execute_sjf_non_preemptive(Process* processes, int n);
void execute_srtf(Process* processes, int n); // Preemptive SJF
void execute_round_robin(Process* processes, int n, int quantum);
void execute_priority_non_preemptive(Process* processes, int n);

// Bonus Algorithms
void execute_priority_with_aging(Process* processes, int n, int age_threshold);
void execute_mlq(Process* processes, int n, int quantum_q1);

#endif //SCHEDULER_H