#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include "scheduler.h"

// [Resource Management]

void init_resources() {
    for(int i=0; i<MAX_RESOURCES; i++) {
        resources[i].id = i;
        resources[i].locked = 0;
        resources[i].owner_id = -1;
    }
}

void mutex_lock(int res_id) {
    if (res_id < 0 || res_id >= MAX_RESOURCES) return;

    if (resources[res_id].locked) {
        printf("[Task %d] Wanted Res %d but locked by Task %d. BLOCKING...\n", 
               current_task, res_id, resources[res_id].owner_id);
        
        tasks[current_task].state = BLOCKED;
        tasks[current_task].waiting_for_res = res_id;
        
        // Force context switch immediately
        raise(SIGALRM); 
    }

    resources[res_id].locked = 1;
    resources[res_id].owner_id = current_task;
    printf("[Task %d] Acquired Res %d\n", current_task, res_id);
}

void mutex_unlock(int res_id) {
    if (res_id < 0 || res_id >= MAX_RESOURCES) return;
    if (resources[res_id].owner_id != current_task) return;

    printf("[Task %d] Releasing Res %d\n", current_task, res_id);
    resources[res_id].locked = 0;
    resources[res_id].owner_id = -1;

    // Wake up ONE blocked task (First Found)
    for (int i = 0; i < num_tasks; i++) {
        if (tasks[i].state == BLOCKED && tasks[i].waiting_for_res == res_id) {
            tasks[i].state = READY;
            tasks[i].waiting_for_res = -1;
            
            // Handover ownership immediately
            resources[res_id].locked = 1;
            resources[res_id].owner_id = i; 
            printf("  -> Waking up Task %d (Granted Lock)\n", i);
            break;
        }
    }
}

// [Task Worker Function]

void task_worker(int id, int resource_to_use) {
    long last_update = get_time_ms();
    
    printf("Task %d STARTED (Work: %dms)\n", id, tasks[id].workload_ms);
    
    while (tasks[id].remaining_ms > 0) {
        // 1. Simulate Work
        long now = get_time_ms();
        if (now > last_update) {
            tasks[id].remaining_ms -= (now - last_update);
            last_update = now;
        }
        
        // Burn CPU
        for(volatile int i=0; i<10000; i++); 

        // 2. Resource Simulation (at 50% progress)
        if (resource_to_use != -1 && tasks[id].remaining_ms < tasks[id].workload_ms / 2) {
            mutex_lock(resource_to_use);
            for(volatile int k=0; k<5000000; k++); 
            mutex_unlock(resource_to_use);
            resource_to_use = -1; 
            last_update = get_time_ms();
        }
    }

    tasks[id].finish_time = get_time_ms();
    tasks[id].state = FINISHED;
    printf("Task %d COMPLETED\n", id);
    
    // Immediate yield
    raise(SIGALRM);
    while(1);
}