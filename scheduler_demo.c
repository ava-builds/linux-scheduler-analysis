
#include <stdio.h>

typedef struct {
    int pid;
    int priority;
    int runtime;
} Task;

Task tasks[3] = {
    {101, 3, 5},
    {102, 1, 3},
    {103, 2, 4}
};

Task *current = NULL;

// Select the task with the highest priority
Task *pick_next_task(void) {
    Task *next = NULL;

    for (int i = 0; i < 3; i++) {
        if (tasks[i].runtime > 0) {
            if (next == NULL ||
                tasks[i].priority < next->priority) {
                next = &tasks[i];
            }
        }
    }
    return next;
}

// Switch from current task to next task
void context_switch(Task *next) {
    if (current != next) {
        printf("Context switch: %d -> %d\n",
               current ? current->pid : -1,
               next->pid);
        current = next;
    }
}

// Core scheduling function
void __schedule(void) {
    Task *next = pick_next_task();

    if (next == NULL) {
        printf("All tasks completed.\n");
        return;
    }

    context_switch(next);

    printf("Running PID %d\n", current->pid);
    current->runtime--;
}

// Entry point of scheduler
void schedule(void) {
    printf("Scheduler called\n");
    __schedule();
}

int main(void) {
    for (int i = 0; i < 12; i++) {
        schedule();
    }

    return 0;
}
