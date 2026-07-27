#include "scheduler.h"
#include <stdio.h>
#include <limits.h>

// Helper to reset calculated stats before running a new algorithm
void reset_processes(Process* processes, int n) {
    for (int i = 0; i < n; i++) {
        processes[i].remaining_time = processes[i].burst_time;
        processes[i].first_execution_time = -1;
        processes[i].completion_time = 0;
        processes[i].waiting_time = 0;
        processes[i].turnaround_time = 0;
        processes[i].response_time = 0;
        processes[i].is_completed = false;

        // Bonus Resets
        processes[i].current_priority = processes[i].priority;
        processes[i].wait_ticks = 0;
        // Assign queue based on base priority: 1-2 goes to High Q (1), 3+ goes to Low Q (2)
        processes[i].queue_level = (processes[i].priority <= 2) ? 1 : 2;
    }
}

// Calculate and print final metrics table
void print_metrics(Process* processes, int n) {
    float total_waiting = 0, total_turnaround = 0, total_response = 0;

    printf("\nPID\tWaiting\tTurnaround\tResponse\n");
    printf("------------------------------------------------\n");
    for (int i = 0; i < n; i++) {
        printf("%d\t%d\t%d\t\t%d\n",
            processes[i].pid,
            processes[i].waiting_time,
            processes[i].turnaround_time,
            processes[i].response_time);

        total_waiting += processes[i].waiting_time;
        total_turnaround += processes[i].turnaround_time;
        total_response += processes[i].response_time;
    }
    printf("------------------------------------------------\n");
    printf("Avg\t%.2f\t%.2f\t\t%.2f\n\n",
        total_waiting / n, total_turnaround / n, total_response / n);
}

// BONUS 1: Graphical ASCII Gantt Chart
// BONUS 1: Graphical Colored ANSI Gantt Chart
void print_graphical_gantt_chart(GanttSegment* chart, int count) {
    if (count == 0) return;
    printf("\nGraphical Gantt Chart:\n\n");

    // ANSI Color codes for terminal backgrounds
    const char* colors[] = {
        "\033[41m", // Red
        "\033[42m", // Green
        "\033[43m", // Yellow
        "\033[44m", // Blue
        "\033[45m", // Magenta
        "\033[46m"  // Cyan
    };
    const char* reset = "\033[0m";
    const char* idle_color = "\033[100m"; // Dark Grey
    const char* text_color = "\033[97m";  // Bright White text

    // 1. Print the colored bars
    for (int i = 0; i < count; i++) {
        int duration = chart[i].end_time - chart[i].start_time;
        if (duration == 0) continue;

        // Assign a consistent color based on PID (or grey if IDLE)
        const char* bg_color = (chart[i].pid == -1) ? idle_color : colors[chart[i].pid % 6];

        // Calculate proportional width (2 spaces per time unit, minimum 6 to fit text)
        int width = duration * 2;
        if (width < 6) width = 6;

        char label[10];
        if (chart[i].pid == -1) sprintf(label, "IDLE");
        else sprintf(label, "P%d", chart[i].pid);

        int padding_left = (width - strlen(label)) / 2;
        int padding_right = width - strlen(label) - padding_left;

        printf("%s%s", bg_color, text_color);
        for(int p = 0; p < padding_left; p++) printf(" ");
        printf("%s", label);
        for(int p = 0; p < padding_right; p++) printf(" ");
        printf("%s", reset);
    }
    printf("\n");

    // 2. Print the timeline accurately below the bars
    printf("%-2d", chart[0].start_time);
    for (int i = 0; i < count; i++) {
        int duration = chart[i].end_time - chart[i].start_time;
        if (duration == 0) continue;

        int width = duration * 2;
        if (width < 6) width = 6;

        for(int w = 0; w < width - 2; w++) printf(" ");
        printf("%-2d", chart[i].end_time);
    }
    printf("\n\n");
}

// 1. FCFS (First Come First Served)
void execute_fcfs(Process* processes, int n) {
    reset_processes(processes, n);
    GanttSegment chart[1000];
    int chart_index = 0;
    int current_time = 0;

    for (int i = 0; i < n; i++) {
        if (current_time < processes[i].arrival_time) {
            chart[chart_index++] = (GanttSegment){-1, current_time, processes[i].arrival_time};
            current_time = processes[i].arrival_time;
        }

        processes[i].first_execution_time = current_time;
        chart[chart_index++] = (GanttSegment){processes[i].pid, current_time, current_time + processes[i].burst_time};
        current_time += processes[i].burst_time;

        processes[i].completion_time = current_time;
        processes[i].turnaround_time = processes[i].completion_time - processes[i].arrival_time;
        processes[i].waiting_time = processes[i].turnaround_time - processes[i].burst_time;
        processes[i].response_time = processes[i].first_execution_time - processes[i].arrival_time;
    }

    print_graphical_gantt_chart(chart, chart_index);
    print_metrics(processes, n);
}

// 2. SJF (Non-preemptive)
void execute_sjf_non_preemptive(Process* processes, int n) {
    reset_processes(processes, n);
    GanttSegment chart[1000];
    int chart_index = 0;
    int current_time = 0;
    int completed = 0;

    while (completed != n) {
        int idx = -1;
        int min_burst = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time && !processes[i].is_completed) {
                if (processes[i].burst_time < min_burst) {
                    min_burst = processes[i].burst_time;
                    idx = i;
                }
            }
        }

        if (idx != -1) {
            processes[idx].first_execution_time = current_time;
            chart[chart_index++] = (GanttSegment){processes[idx].pid, current_time, current_time + processes[idx].burst_time};
            current_time += processes[idx].burst_time;

            processes[idx].completion_time = current_time;
            processes[idx].turnaround_time = processes[idx].completion_time - processes[idx].arrival_time;
            processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
            processes[idx].response_time = processes[idx].first_execution_time - processes[idx].arrival_time;
            processes[idx].is_completed = true;
            completed++;
        } else {
            // CPU is idle
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!processes[i].is_completed && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            chart[chart_index++] = (GanttSegment){-1, current_time, next_arrival};
            current_time = next_arrival;
        }
    }
    print_graphical_gantt_chart(chart, chart_index);
    print_metrics(processes, n);
}

// 3. SRTF (Preemptive SJF)
void execute_srtf(Process* processes, int n) {
    reset_processes(processes, n);
    GanttSegment chart[10000];
    int chart_index = 0;
    int current_time = 0;
    int completed = 0;
    int prev_idx = -2;

    while (completed != n) {
        int idx = -1;
        int min_remaining = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time && !processes[i].is_completed) {
                if (processes[i].remaining_time < min_remaining) {
                    min_remaining = processes[i].remaining_time;
                    idx = i;
                }
            }
        }

        if (idx != -1) {
            if (processes[idx].first_execution_time == -1) {
                processes[idx].first_execution_time = current_time;
            }

            // Gantt Chart tracking for preemption
            if (idx != prev_idx) {
                chart[chart_index++] = (GanttSegment){processes[idx].pid, current_time, current_time + 1};
            } else {
                chart[chart_index - 1].end_time = current_time + 1;
            }

            processes[idx].remaining_time--;
            current_time++;
            prev_idx = idx;

            if (processes[idx].remaining_time == 0) {
                processes[idx].completion_time = current_time;
                processes[idx].turnaround_time = processes[idx].completion_time - processes[idx].arrival_time;
                processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
                processes[idx].response_time = processes[idx].first_execution_time - processes[idx].arrival_time;
                processes[idx].is_completed = true;
                completed++;
            }
        } else {
            if (prev_idx != -1) {
                chart[chart_index++] = (GanttSegment){-1, current_time, current_time + 1};
            } else {
                chart[chart_index - 1].end_time = current_time + 1;
            }
            current_time++;
            prev_idx = -1;
        }
    }
    print_graphical_gantt_chart(chart, chart_index);
    print_metrics(processes, n);
}

// 4. Round Robin
void execute_round_robin(Process* processes, int n, int quantum) {
    reset_processes(processes, n);
    GanttSegment chart[10000];
    int chart_index = 0;

    int queue[1000];
    int front = 0, rear = 0;
    bool in_queue[1000] = {false};

    int current_time = 0;
    int completed = 0;

    // Initial push to queue
    for (int i = 0; i < n; i++) {
        if (processes[i].arrival_time <= current_time) {
            queue[rear++] = i;
            in_queue[i] = true;
        }
    }

    while (completed != n) {
        if (front < rear) {
            int idx = queue[front++];

            if (processes[idx].first_execution_time == -1) {
                processes[idx].first_execution_time = current_time;
            }

            int exec_time = (processes[idx].remaining_time > quantum) ? quantum : processes[idx].remaining_time;

            chart[chart_index++] = (GanttSegment){processes[idx].pid, current_time, current_time + exec_time};

            current_time += exec_time;
            processes[idx].remaining_time -= exec_time;

            // Check for new arrivals while process was executing
            for (int i = 0; i < n; i++) {
                if (processes[i].arrival_time <= current_time && processes[i].arrival_time > current_time - exec_time && !in_queue[i] && !processes[i].is_completed) {
                    queue[rear++] = i;
                    in_queue[i] = true;
                }
            }

            if (processes[idx].remaining_time > 0) {
                queue[rear++] = idx; // Re-add to queue
            } else {
                processes[idx].completion_time = current_time;
                processes[idx].turnaround_time = processes[idx].completion_time - processes[idx].arrival_time;
                processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
                processes[idx].response_time = processes[idx].first_execution_time - processes[idx].arrival_time;
                processes[idx].is_completed = true;
                completed++;
            }
        } else {
            // Queue is empty, CPU is idle
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!processes[i].is_completed && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            chart[chart_index++] = (GanttSegment){-1, current_time, next_arrival};
            current_time = next_arrival;

            // Add the newly arrived process to queue
            for (int i = 0; i < n; i++) {
                if (processes[i].arrival_time <= current_time && !in_queue[i] && !processes[i].is_completed) {
                    queue[rear++] = i;
                    in_queue[i] = true;
                }
            }
        }
    }
    print_graphical_gantt_chart(chart, chart_index);
    print_metrics(processes, n);
}

// 5. Priority Scheduling (Non-preemptive)
void execute_priority_non_preemptive(Process* processes, int n) {
    reset_processes(processes, n);
    GanttSegment chart[1000];
    int chart_index = 0;
    int current_time = 0;
    int completed = 0;

    while (completed != n) {
        int idx = -1;
        int highest_priority = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time && !processes[i].is_completed) {
                if (processes[i].priority < highest_priority) {
                    highest_priority = processes[i].priority;
                    idx = i;
                }
            }
        }

        if (idx != -1) {
            processes[idx].first_execution_time = current_time;
            chart[chart_index++] = (GanttSegment){processes[idx].pid, current_time, current_time + processes[idx].burst_time};
            current_time += processes[idx].burst_time;

            processes[idx].completion_time = current_time;
            processes[idx].turnaround_time = processes[idx].completion_time - processes[idx].arrival_time;
            processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
            processes[idx].response_time = processes[idx].first_execution_time - processes[idx].arrival_time;
            processes[idx].is_completed = true;
            completed++;
        } else {
            // CPU is idle
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!processes[i].is_completed && processes[i].arrival_time < next_arrival) {
                    next_arrival = processes[i].arrival_time;
                }
            }
            chart[chart_index++] = (GanttSegment){-1, current_time, next_arrival};
            current_time = next_arrival;
        }
    }
    print_graphical_gantt_chart(chart, chart_index);
    print_metrics(processes, n);
}

// BONUS 3: Priority Scheduling WITH AGING (Preemptive)
void execute_priority_with_aging(Process* processes, int n, int age_threshold) {
    reset_processes(processes, n);
    GanttSegment chart[10000];
    int chart_index = 0;
    int current_time = 0, completed = 0, prev_idx = -2;

    while (completed != n) {
        int idx = -1;
        int highest_priority = INT_MAX;

        // Apply Aging to waiting processes
        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time && !processes[i].is_completed && i != prev_idx) {
                processes[i].wait_ticks++;
                if (processes[i].wait_ticks % age_threshold == 0 && processes[i].current_priority > 0) {
                    processes[i].current_priority--; // Decrease value = Increase priority
                }
            }
        }

        // Find highest priority ready process
        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time && !processes[i].is_completed) {
                if (processes[i].current_priority < highest_priority) {
                    highest_priority = processes[i].current_priority;
                    idx = i;
                } else if (processes[i].current_priority == highest_priority) {
                    // Tie breaker: Arrival time
                    if (idx == -1 || processes[i].arrival_time < processes[idx].arrival_time) {
                        idx = i;
                    }
                }
            }
        }

        if (idx != -1) {
            if (processes[idx].first_execution_time == -1) processes[idx].first_execution_time = current_time;

            if (idx != prev_idx) {
                chart[chart_index++] = (GanttSegment){processes[idx].pid, current_time, current_time + 1};
            } else {
                chart[chart_index - 1].end_time = current_time + 1;
            }

            processes[idx].remaining_time--;
            processes[idx].wait_ticks = 0; // Reset wait ticks when executing
            current_time++;
            prev_idx = idx;

            if (processes[idx].remaining_time == 0) {
                processes[idx].completion_time = current_time;
                processes[idx].turnaround_time = processes[idx].completion_time - processes[idx].arrival_time;
                processes[idx].waiting_time = processes[idx].turnaround_time - processes[idx].burst_time;
                processes[idx].response_time = processes[idx].first_execution_time - processes[idx].arrival_time;
                processes[idx].is_completed = true;
                completed++;
            }
        } else {
            if (prev_idx != -1) chart[chart_index++] = (GanttSegment){-1, current_time, current_time + 1};
            else chart[chart_index - 1].end_time = current_time + 1;
            current_time++;
            prev_idx = -1;
        }
    }
    print_graphical_gantt_chart(chart, chart_index);
    print_metrics(processes, n);
}

// BONUS 2: Multilevel Queue (MLQ)
// Q1: High Priority (Round Robin), Q2: Low Priority (FCFS)
void execute_mlq(Process* processes, int n, int quantum_q1) {
    reset_processes(processes, n);
    GanttSegment chart[10000];
    int chart_index = 0, current_time = 0, completed = 0;

    // RR specific trackers
    int current_quantum = 0;
    int running_idx = -1;

    while (completed != n) {
        int idx_to_run = -1;

        // 1. Check Q1 (High Priority - RR)
        int q1_ready = -1;
        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time && !processes[i].is_completed && processes[i].queue_level == 1) {
                // Simplified RR selection logic for tick-based simulation
                if (running_idx == i && current_quantum < quantum_q1) {
                    q1_ready = i; // Keep running current if quantum allows
                    break;
                }
                if (q1_ready == -1 && running_idx != i) {
                    q1_ready = i; // Pick next available
                }
            }
        }

        // 2. Check Q2 (Low Priority - FCFS) if Q1 is empty
        int q2_ready = -1;
        if (q1_ready == -1) {
            for (int i = 0; i < n; i++) {
                if (processes[i].arrival_time <= current_time && !processes[i].is_completed && processes[i].queue_level == 2) {
                    if (q2_ready == -1 || processes[i].arrival_time < processes[q2_ready].arrival_time) {
                        q2_ready = i;
                    }
                }
            }
        }

        // Execution Decision
        idx_to_run = (q1_ready != -1) ? q1_ready : q2_ready;

        if (idx_to_run != -1) {
            if (processes[idx_to_run].first_execution_time == -1) processes[idx_to_run].first_execution_time = current_time;

            if (running_idx != idx_to_run) {
                chart[chart_index++] = (GanttSegment){processes[idx_to_run].pid, current_time, current_time + 1};
                current_quantum = 1;
            } else {
                chart[chart_index - 1].end_time = current_time + 1;
                current_quantum++;
            }

            processes[idx_to_run].remaining_time--;
            current_time++;
            running_idx = idx_to_run;

            if (processes[idx_to_run].remaining_time == 0) {
                processes[idx_to_run].completion_time = current_time;
                processes[idx_to_run].turnaround_time = processes[idx_to_run].completion_time - processes[idx_to_run].arrival_time;
                processes[idx_to_run].waiting_time = processes[idx_to_run].turnaround_time - processes[idx_to_run].burst_time;
                processes[idx_to_run].response_time = processes[idx_to_run].first_execution_time - processes[idx_to_run].arrival_time;
                processes[idx_to_run].is_completed = true;
                completed++;
                running_idx = -1;
            } else if (processes[idx_to_run].queue_level == 1 && current_quantum == quantum_q1) {
                // Quantum expired for RR, force context switch next tick
                running_idx = -1;
            }
        } else {
            if (running_idx != -1) chart[chart_index++] = (GanttSegment){-1, current_time, current_time + 1};
            else chart[chart_index - 1].end_time = current_time + 1;
            current_time++;
            running_idx = -1;
        }
    }
    print_graphical_gantt_chart(chart, chart_index);
    print_metrics(processes, n);
}