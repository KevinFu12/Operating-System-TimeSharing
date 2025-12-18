#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <ucontext.h>
#include <stdbool.h>

// [Configuration]
#define MAX_TASKS 10
#define MAX_RESOURCES 5
#define STACK_SIZE 16384

// [Enums]
typedef enum { ALG_FCFS, ALG_SJF, ALG_RR, ALG_PRIORITY, ALG_MLFQ } sched_algo_t;
typedef enum { READY, RUNNING, BLOCKED, FINISHED } task_state_t;

// [Data Structures]
typedef struct {
    int id;
    int locked;     
    int owner_id;   
} resource_t;

typedef struct {
    int id;
    ucontext_t ctx;
    char stack[STACK_SIZE];
    
    // Properties
    task_state_t state;
    int priority;       
    int current_queue;  
    int workload_ms;    
    int remaining_ms;   
    
    // Resource Management
    int waiting_for_res; 

    // Metrics
    long arrival_time;
    long start_time;
    long finish_time;
} task_t;

// [Global Variables (Extern)]
extern task_t tasks[MAX_TASKS];
extern resource_t resources[MAX_RESOURCES];
extern int num_tasks;
extern int current_task;
extern int quantum_ms;
extern sched_algo_t algorithm;
extern long start_time_global;

// [Function Prototypes]
long get_time_ms();
void init_resources();
void mutex_lock(int res_id);
void mutex_unlock(int res_id);
void task_worker(int id, int resource_to_use);
void scheduler_handler(int signum);
void install_timer();

#endif