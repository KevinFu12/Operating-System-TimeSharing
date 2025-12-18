#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include "scheduler.h"

int main(int argc, char **argv) {
    if (argc < 4) {
        printf("Usage: %s <num_tasks> <quantum_ms> <algo: 0=FCFS, 1=SJF, 2=RR, 3=Prio, 4=MLFQ>\n", argv[0]);
        return 1;
    }

    struct timeval tv_start;
    gettimeofday(&tv_start, NULL);
    start_time_global = (tv_start.tv_sec * 1000) + (tv_start.tv_usec / 1000);

    num_tasks = atoi(argv[1]);
    if (num_tasks > MAX_TASKS) num_tasks = MAX_TASKS;
    quantum_ms = atoi(argv[2]);
    algorithm = (sched_algo_t)atoi(argv[3]);

    init_resources();

    printf("--- Simulating %d Tasks with Algo %d ---\n", num_tasks, algorithm);

    // Create Tasks
    srand(time(NULL));
    for (int i = 0; i < num_tasks; i++) {
        getcontext(&tasks[i].ctx);
        tasks[i].ctx.uc_stack.ss_sp = tasks[i].stack;
        tasks[i].ctx.uc_stack.ss_size = STACK_SIZE;
        tasks[i].ctx.uc_link = NULL;

        tasks[i].id = i;
        tasks[i].state = READY;
        tasks[i].arrival_time = get_time_ms();
        tasks[i].workload_ms = 200 + (rand() % 400); 
        tasks[i].remaining_ms = tasks[i].workload_ms;
        tasks[i].priority = rand() % 10; 
        tasks[i].current_queue = 0;
        tasks[i].waiting_for_res = -1;
        
        int use_res = (i % 2 == 0) ? 0 : -1;
        
        makecontext(&tasks[i].ctx, (void (*)(void))task_worker, 2, i, use_res);
        printf("Created Task %d: Work=%dms, Prio=%d, UsesRes=%d\n", i, tasks[i].workload_ms, tasks[i].priority, use_res);
    }

    install_timer();
    
    // Start first task
    scheduler_handler(0);

    while(1);
    return 0;
}