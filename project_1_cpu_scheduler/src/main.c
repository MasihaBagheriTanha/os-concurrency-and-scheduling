#include <stdio.h>
#include <stdlib.h>
#include "scheduler.h"

void sort_by_arrival(Process* processes, int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (processes[j].arrival_time > processes[j + 1].arrival_time) {
                Process temp = processes[j];
                processes[j] = processes[j + 1];
                processes[j + 1] = temp;
            }
        }
    }
}

// Helper to clear screen for interactive feel
void clear_screen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

int main() {
    Process processes[100];
    int n = 0;
    int input_mode = 0;

    clear_screen();
    printf("=== Interactive CPU Scheduler ===\n");
    printf("1. Read processes from file (input.txt)\n");
    printf("2. Enter processes manually\n");
    printf("Choose input method: ");
    if(scanf("%d", &input_mode) != 1) return 1;

    if (input_mode == 1) {
        char filename[256];
        printf("Enter filename (or press enter for default 'input.txt'): ");
        // basic fallback logic
        FILE *file = fopen("input.txt", "r");
        if (!file) {
            printf("Error: Could not open input.txt\n");
            return 1;
        }
        char line[256];
        fgets(line, sizeof(line), file); // skip header
        while (fgets(line, sizeof(line), file)) {
            if (sscanf(line, "%d,%d,%d,%d", &processes[n].pid, &processes[n].arrival_time,
                       &processes[n].burst_time, &processes[n].priority) == 4) {
                n++;
            }
        }
        fclose(file);
    } else {
        printf("\nHow many processes do you want to enter? ");
        scanf("%d", &n);
        for (int i = 0; i < n; i++) {
            printf("\n--- Process %d ---\n", i + 1);
            processes[i].pid = i + 1;
            printf("Arrival Time: ");
            scanf("%d", &processes[i].arrival_time);
            printf("Burst Time: ");
            scanf("%d", &processes[i].burst_time);
            printf("Priority (Lower number = Higher Priority): ");
            scanf("%d", &processes[i].priority);
        }
    }

    if (n == 0) {
        printf("Error: No valid processes.\n");
        return 1;
    }

    sort_by_arrival(processes, n);

    int choice;
    while (1) {
        printf("\n=== CPU Scheduler Simulator ===\n");
        printf("1. FCFS\n");
        printf("2. SJF (Non-preemptive)\n");
        printf("3. SRTF (Preemptive SJF)\n");
        printf("4. Round Robin\n");
        printf("5. Priority Scheduling (Standard)\n");
        printf("6. [Bonus] Priority Scheduling with AGING\n");
        printf("7. [Bonus] Multilevel Queue (MLQ)\n");
        printf("8. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) break;

        clear_screen();
        switch (choice) {
            case 1:
                printf("\n--- FCFS ---\n");
                execute_fcfs(processes, n);
                break;
            case 2:
                printf("\n--- SJF (Non-preemptive) ---\n");
                execute_sjf_non_preemptive(processes, n);
                break;
            case 3:
                printf("\n--- SRTF (Preemptive SJF) ---\n");
                execute_srtf(processes, n);
                break;
            case 4:
                printf("Enter Time Quantum: ");
                int q; scanf("%d", &q);
                printf("\n--- Round Robin (Q=%d) ---\n", q);
                execute_round_robin(processes, n, q);
                break;
            case 5:
                printf("\n--- Priority Scheduling ---\n");
                execute_priority_non_preemptive(processes, n);
                break;
            case 6:
                printf("\n--- Priority Scheduling with AGING ---\n");
                printf("(Waiting 5 time units increases priority by 1)\n");
                execute_priority_with_aging(processes, n, 5);
                break;
            case 7:
                printf("\n--- Multilevel Queue (MLQ) ---\n");
                printf("Q1: High Priority (1-2) [RR Q=3], Q2: Low Priority (3+) [FCFS]\n");
                execute_mlq(processes, n, 3);
                break;
            case 8:
                return 0;
            default:
                printf("Invalid choice.\n");
        }

        // Pause before looping back
        printf("\nPress Enter to return to menu...");
        getchar(); getchar();
        clear_screen();
    }
    return 0;
}