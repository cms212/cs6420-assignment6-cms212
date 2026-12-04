#include "scheduler.h"
#include <cstdio>
#include <cstring>
#include <numeric>

using namespace std;

/*
Select which task is executed next. Will decide based on what scheduling policy is being used. 
*/
Task* select_next_task(Task tasks[], int task_count, SchedulingPolicy policy) {

    Task* selected = nullptr;

    for (int i = 0; i < task_count; i++) {

        Task& task = tasks[i];

        //Continue past a task if it's execution has been completed and it hasn't been released
        //again
        if (task.remaining_time <= 0) {
            continue;
        }

        //Selects the first task in the array that has been released and still has execution time left
        if (selected == nullptr) {

            selected = &task;
            continue;

        }

        //Grabs metric by which to assign priorty for the selected task and the rest of the tasks according to 
        //selected scheduling policy
        int task_priority = (policy == SchedulingPolicy::RMS) ? task.period : task.relative_deadline;
        int selected_priority = (policy == SchedulingPolicy::RMS) ? selected->period : selected->relative_deadline;

        //Updates selected if the task has a higher priority than than the currently selected task. Ties are broken 
        //using alphabetic ordering of task names.
        if (task_priority < selected_priority || (task_priority == selected_priority && strcmp(task.id, selected->id) < 0)) {

            selected = &task;

        }

    }

    return selected;

}

/*
Scheduler function to simulate CPU ticks. takes in the tasks to be scheduled and what policy will be used to assign priority.
Returns results of the simultaion whether no tasks failed to complete execution within the schdule period or whether a task 
failed to complete it's execution by it's relative deadline in the scheduling period.
*/
SimulationResult scheduler(Task tasks[], int task_count, SchedulingPolicy policy, bool do_print) {
    
    const char* policy_name = (policy == SchedulingPolicy::RMS) ? "RMS" : "DMS";//Grabs a string of the schduling poicy being used for output purposes
    int execution_period = 1;//variable to store total execution period of scheduler. Based on least common multiple of all tasks required execution time

    //initialize tasks back to default values for reuse. Computes the least common multiple of all tasks relative execution time
    for (int i = 0; i < task_count; i++) {

        tasks[i].remaining_time = 0;
        tasks[i].absolute_deadline = 0;
        execution_period = lcm(execution_period, tasks[i].period);

    }

    if (do_print){
        printf("\n%s simulation: 0 to %d\n", policy_name, execution_period);
    }

    //Simulated clock. Each increment of variable time is one tick of the "processor"
    for (int time = 0; time <= execution_period; time++) {

        for (int i = 0; i < task_count; i++) {

            const Task& task = tasks[i];

            //Check to see if there is still remaing time needed for a task to complete it's execution but we are past
            //the tasks relative deadline. This means a failure to complete a tasks execution before its relative deadline
            if (task.remaining_time > 0 && time >= task.absolute_deadline) {

                if(do_print){
                    printf("t=%d: task %s missed deadline %d (%d ticks remaining)\n",  time, task.id, task.absolute_deadline, task.remaining_time);
                    printf("%s result: FAIL\n", policy_name);
                }

                //Return that a task deadline was missed and which tasks it was that was missed at what time
                return {false, time, task.id};

            }

        }

        //Schedulers execution time is completed. exit the function
        if (time == execution_period) {
            break;
        }

        //Check which tasks are up to be released. Done by seeing if our current value of time is a multiple of a tasks 
        //relative release period. Update the relative deadline of a tasks to be in reference to the time it was realesed
        for (int i = 0; i < task_count; i++) {

            Task& task = tasks[i];

            if (time % task.period == 0) {

                task.remaining_time = task.execution_time;
                task.absolute_deadline = time + task.relative_deadline;

                if (do_print){
                    printf("t=%d: released %s (deadline %d)\n", time, task.id, task.absolute_deadline);
                }

            }

        }

        //Grab the task that has priority based on what schedule policy is selected.
        Task* selected = select_next_task(tasks, task_count, policy);

        //If all tasks are completed and none have yet to be released than the "processor" is idle
        if (selected == nullptr) {

            if(do_print){
                printf("[%d, %d): idle\n", time, time + 1);
            }

        }

        //Decrement the remaining time needed for a tasks execution if the task is completed on the current tick. Output a note
        //of its completion
        else {

            selected->remaining_time--;

            if (do_print){
                printf("[%d, %d): task %s (%d ticks remaining)\n", time, time + 1, selected->id, selected->remaining_time);
            }

            if (selected->remaining_time == 0) {

                if (do_print){
                    printf("t=%d: completed %s\n", time + 1, selected->id);
                }

            }

        }

    }

    if(do_print){
        printf("%s result: PASS\nNo task deadlines missed with an execution time of %d\n", policy_name, execution_period);
    }
    
    //Return true if all tasks were completed by their relative deadlines all throughout the scheduling period
    return {true};
    
}
