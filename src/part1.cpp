#include "scheduler.h"
#include <cstdio>

/*
Main function running the results of the Tasks defined in the tasks[] array through the scheduler. Results
from a rate monotonic schedule and a deadline monotonic schedule. Results will either be all tasks completed succesully in
one period of excution time or if a tasks miss occured when a tasks missed completing its total execution by it's relative 
deadline. Rate montonic schedule will assign priority based on tasks period meaning the time between releases. Deadline monotonic 
scheduling assigns priority according to relative deadline meaning the tasks that has the soonest deadline for completion realtive to its
release time will get priority
*/
int main() {
    Task tasks[] = {
        {"A", 2, 10, 10},
        {"B", 3, 15, 4},
        {"C", 4, 20, 20},
    };

    //Scheduling starts at time 0. All tasks are ready for execution at time 0
    const int release_time = 0;

    printf("Initial jobs released at time %d\n", release_time);
    printf("Task  Exec_Time   Period   Relative_Deadline   Remaining  Absolute deadline\n");

    //Initialize tasks at intial start with their relative deadlines using the latest release time as a reference for the start
    for (Task& task : tasks) {

        task.remaining_time = task.execution_time;
        task.absolute_deadline = release_time + task.relative_deadline;

        printf("%-4s  %-10d  %-7d  %-18d  %-9d  %d\n", task.id, task.execution_time, task.period, task.relative_deadline, task.remaining_time, task.absolute_deadline);
                    
    }

    const int task_count = sizeof(tasks) / sizeof(tasks[0]);
    Task* rms_task = select_next_task(tasks, task_count, SchedulingPolicy::RMS); //Which tasks would be given initial proiority with a rate monotonic schedule
    Task* dms_task = select_next_task(tasks, task_count, SchedulingPolicy::DMS); //Which tasks would be given initial priority with a deadline monotonic schedule

    printf("\nPriority RMS task: %s\n", rms_task->id);
    printf("Priority DMS task: %s\n", dms_task->id);

    scheduler(tasks, task_count, SchedulingPolicy::RMS, true); //Running tasks through the scheduler with a rate monotonic priority
    scheduler(tasks, task_count, SchedulingPolicy::DMS, true); //Running tasks through the scheduler with a deadline monotonic priority

    return 0;
}