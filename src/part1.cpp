#include <cstdio>
#include <cstring>
#include <numeric>

using namespace std;

struct Task {
    const char* id;
    int execution_time;
    int period;
    int relative_deadline;

    int remaining_time = 0;
    int absolute_deadline = 0;
};

enum class SchedulingPolicy {
    RMS,
    DMS,
};

Task* select_next_task(Task tasks[], int task_count, SchedulingPolicy policy) {
    Task* selected = nullptr;

    for (int i = 0; i < task_count; ++i) {
        Task& task = tasks[i];

        if (task.remaining_time <= 0) {
            continue;
        }

        if (selected == nullptr) {
            selected = &task;
            continue;
        }

        int task_priority = (policy == SchedulingPolicy::RMS)
                                ? task.period : task.relative_deadline;
        int selected_priority = (policy == SchedulingPolicy::RMS)
                                    ? selected->period : selected->relative_deadline;

        if (task_priority < selected_priority ||
            (task_priority == selected_priority &&
            strcmp(task.id, selected->id) < 0)) {
            selected = &task;
        }
    }

    return selected;
}

bool scheduler(Task tasks[], int task_count, SchedulingPolicy policy) {
    const char* policy_name = (policy == SchedulingPolicy::RMS) ? "RMS" : "DMS";
    int execution_period = 1;

    for (int i = 0; i < task_count; i++) {
        tasks[i].remaining_time = 0;
        tasks[i].absolute_deadline = 0;
        execution_period = lcm(execution_period, tasks[i].period);
    }

    std::printf("\n%s simulation: 0 to %d\n", policy_name, execution_period);

    for (int time = 0; time <= execution_period; time++) {

        for (int i = 0; i < task_count; i++) {
            const Task& task = tasks[i];
            if (task.remaining_time > 0 && time >= task.absolute_deadline) {
                std::printf("t=%d: task %s missed deadline %d (%d ticks remaining)\n",
                            time, task.id, task.absolute_deadline, task.remaining_time);
                std::printf("%s result: FAIL\n", policy_name);
                return false;
            }
        }

        if (time == execution_period) {
            break;
        }

        for (int i = 0; i < task_count; i++) {
            Task& task = tasks[i];
            if (time % task.period == 0) {
                task.remaining_time = task.execution_time;
                task.absolute_deadline = time + task.relative_deadline;
                std::printf("t=%d: released %s (deadline %d)\n",
                            time, task.id, task.absolute_deadline);
            }
        }

        Task* selected = select_next_task(tasks, task_count, policy);
        if (selected == nullptr) {
            std::printf("[%d, %d): idle\n", time, time + 1);
        } else {
            selected->remaining_time--;
            std::printf("[%d, %d): task %s (%d ticks remaining)\n",
                        time, time + 1, selected->id, selected->remaining_time);
            if (selected->remaining_time == 0) {
                std::printf("t=%d: completed %s\n", time + 1, selected->id);
            }
        }
    }

    std::printf("%s result: PASS\nNo task deadlines missed with an execution period of %d ticks\n",
                policy_name, execution_period);
    return true;
}

int main() {
    Task tasks[] = {
        {"A", 2, 10, 10},
        {"B", 3, 15, 4},
        {"C", 4, 20, 20},
    };

    const int release_time = 0;

    printf("Initial jobs released at time %d\n", release_time);
    printf("Task  Exec_Time   Period   Relative_Deadline   Remaining  Absolute deadline\n");

    for (Task& task : tasks) {
        task.remaining_time = task.execution_time;
        task.absolute_deadline = release_time + task.relative_deadline;

        printf("%-4s  %-10d  %-7d  %-18d  %-9d  %d\n",
                    task.id, task.execution_time, task.period,
                    task.relative_deadline, task.remaining_time,
                    task.absolute_deadline);
    }

    const int task_count = sizeof(tasks) / sizeof(tasks[0]);
    Task* rms_task = select_next_task(tasks, task_count, SchedulingPolicy::RMS);
    Task* dms_task = select_next_task(tasks, task_count, SchedulingPolicy::DMS);

    printf("\nPriority RMS task: %s\n", rms_task->id);
    printf("Priority DMS task: %s\n", dms_task->id);

    scheduler(tasks, task_count, SchedulingPolicy::RMS);
    scheduler(tasks, task_count, SchedulingPolicy::DMS);

    return 0;
}

