#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <string.h>
#include <limits.h>
#include <signal.h>
#include "scheduler.h"

// Definition of Global Variables
task_t tasks[MAX_TASKS];
resource_t resources[MAX_RESOURCES];
int num_tasks = 0;
int current_task = -1;
int quantum_ms = 0;
sched_algo_t algorithm;
long start_time_global;

long get_time_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000) + (tv.tv_usec / 1000) - start_time_global;
}

int pick_next_task() {
    int best_candidate = -1;

    switch (algorithm) {
        case ALG_FCFS: 
            for (int i = 0; i < num_tasks; i++) {
                if (tasks[i].state == READY) return i; 
            }
            break;

        case ALG_SJF:
            {
                int min_rem = INT_MAX;
                for (int i = 0; i < num_tasks; i++) {
                    if (tasks[i].state == READY && tasks[i].remaining_ms < min_rem) {
                        min_rem = tasks[i].remaining_ms;
                        best_candidate = i;
                    }
                }
            }
            break;

        case ALG_RR:
            for (int i = 1; i <= num_tasks; i++) {
                int idx = (current_task + i) % num_tasks;
                if (tasks[idx].state == READY) return idx;
            }
            break;

        case ALG_PRIORITY:
            {
                int max_prio = -1;
                for (int i = 0; i < num_tasks; i++) {
                    if (tasks[i].state == READY && tasks[i].priority > max_prio) {
                        max_prio = tasks[i].priority;
                        best_candidate = i;
                    }
                }
            }
            break;

        case ALG_MLFQ:
            for (int q = 0; q < 3; q++) {
                for (int i = 0; i < num_tasks; i++) {
                    if (tasks[i].state == READY && tasks[i].current_queue == q) return i;
                }
            }
            break;
    }
    return best_candidate;
}

void scheduler_handler(int signum) {
    if (current_task != -1 && tasks[current_task].state == RUNNING) {
        tasks[current_task].state = READY;
        if (algorithm == ALG_MLFQ && tasks[current_task].current_queue < 2) {
            tasks[current_task].current_queue++;
        }
    }

    int next = pick_next_task();

    if (next == -1) {
        bool all_done = true;
        for(int i=0; i<num_tasks; i++) if(tasks[i].state != FINISHED) all_done = false;
        
        if (all_done) {
            printf("\n--- All Tasks Completed ---\n");
            printf("\nID | Prio | Workload | Arrive | Start | Finish | Wait | Turnaround\n");
            printf("---|------|----------|--------|-------|--------|------|-----------\n");
            double avg_turnaround = 0;
            for(int i=0; i<num_tasks; i++) {
                task_t *t = &tasks[i];
                long turn = t->finish_time - t->arrival_time;
                long wait = turn - t->workload_ms;
                avg_turnaround += turn;
                printf("%2d | %4d | %8d | %6ld | %5ld | %6ld | %4ld | %9ld\n",
                    t->id, t->priority, t->workload_ms, t->arrival_time, 
                    t->start_time, t->finish_time, wait, turn);
            }
            printf("Average Turnaround: %.2f ms\n", avg_turnaround/num_tasks);
            exit(0);
        }
        return; 
    }

    int prev = current_task;
    current_task = next;
    tasks[current_task].state = RUNNING;

    if (tasks[current_task].start_time == 0) 
        tasks[current_task].start_time = get_time_ms();

    if (prev != current_task) {
        if (prev != -1) swapcontext(&tasks[prev].ctx, &tasks[current_task].ctx);
        else setcontext(&tasks[current_task].ctx);
    }
}

void install_timer() {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = scheduler_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGALRM, &sa, NULL);

    if (algorithm == ALG_FCFS || algorithm == ALG_SJF) return;

    struct itimerval timer;
    timer.it_value.tv_sec = 0;
    timer.it_value.tv_usec = quantum_ms * 1000;
    timer.it_interval = timer.it_value;
    setitimer(ITIMER_REAL, &timer, NULL);
}