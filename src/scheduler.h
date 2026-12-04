#ifndef SCHEDULER_H
#define SCHEDULER_H

//Tasks strict to represent a task
struct Task {
    const char* id;
    int execution_time;         //Amount of time(cpu ticks) to complete a paticular task
    int period;                 //Time of(cpu ticks)in between when a task gets released all tasks are realsed at time = 0
    int relative_deadline;      //The deadline of time that is required for a task to complete starting at the latest time it was released
    int remaining_time = 0;     //How much time(cpu ticks) are still required to finish a tasks execution
    int absolute_deadline = 0;  //Stores the time in the schduling period that the tasks must be completed by. Example if time within the 
                                //schedule is time = 40 and the tasks relative deadline is 5 than this variable will be equal to 45
};

enum class SchedulingPolicy {

    RMS, //Rate montonic schdule. Assigns priority based on which tasks has the shorter release period
    DMS, //Deadline monotonic scheduling. Assigns priority based on which tasks has the shorter relative deadline

};

struct SimulationResult {

    bool all_deadlines_met;                  //True or false depending on whether no tasks missed their relaitve deadline within the scheduling period
    int first_miss_time = -1;                //Stores the time at which a task's execution ran past it's relative deadline
    const char* first_missed_task = nullptr; //Which task missed it's deadline
    
};

Task* select_next_task(Task tasks[], int task_count, SchedulingPolicy policy);
SimulationResult scheduler(Task tasks[], int task_count, SchedulingPolicy policy, bool do_print);

#endif
