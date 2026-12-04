#include <catch2/catch_all.hpp>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <string>

#include "../src/scheduler.h"

using namespace std;

TEST_CASE("Succesful task completion", "[succesful_tasks]")
{

    SchedulingPolicy policies[] = {SchedulingPolicy::RMS, SchedulingPolicy::DMS};

    SECTION("Test of compeletion of a single tasks by its deadline")
    {

        Task tasks[] = {{"A", 2, 10, 2}};

        for (SchedulingPolicy policy : policies) {

            SimulationResult result = scheduler(tasks, 1, policy, false);

            CHECK(result.all_deadlines_met);
            CHECK(result.first_miss_time == -1);
            CHECK(result.first_missed_task == nullptr);

        }

    }

    SECTION("Test to see if tasks complete under both schedules. Tasks relative deadline matches release period ")
    {

        Task tasks[] = {
            {"C", 3, 20, 20},
            {"A", 1, 5, 5},
            {"B", 2, 10, 10},
        };

        for (SchedulingPolicy policy : policies) {
            CHECK(scheduler(tasks, 3, policy, false).all_deadlines_met);
        }

    }
}

TEST_CASE("Test when it is expected a tasks deadline will be missed under both schedule policies", "[missed_tasks]")
{

    SECTION("Test where tasks require more processing than can fit in the relative deadline")
    {

        Task tasks[] = {{"A", 3, 5, 5}, 
                        {"B", 3, 5, 5}
        };

        SchedulingPolicy policies[] = {SchedulingPolicy::RMS, SchedulingPolicy::DMS};

        for (SchedulingPolicy policy : policies) {
            
            SimulationResult result = scheduler(tasks, 2, policy, false);

            CHECK_FALSE(result.all_deadlines_met);
            CHECK(result.first_miss_time == 5);
            CHECK(string(result.first_missed_task) == "B");

        }

    }

    SECTION("Test for success of one schedule when an expected miss in the other. RMS fail, DMS succeed") //note it is not possible to have an RMS success and DMS failure with current task and schduler implementation
    {

        Task tasks[] = {
            {"A", 2, 10, 10},
            {"B", 3, 15, 4},
            {"C", 4, 20, 20},
        };

        SimulationResult rms = scheduler(tasks, 3, SchedulingPolicy::RMS, false);

        CHECK_FALSE(rms.all_deadlines_met);
        CHECK(rms.first_miss_time == 4);
        CHECK(string(rms.first_missed_task) == "B");

        SimulationResult dm = scheduler(tasks, 3, SchedulingPolicy::DMS, false);

        CHECK(dm.all_deadlines_met);
        CHECK(dm.first_miss_time == -1);
        CHECK(dm.first_missed_task == nullptr);

    }

}

TEST_CASE("Test priority selection by RMS and DMS. Tasks set up should result in the same priority between schedules", "[priority_test]")
{

    Task tasks[] = {
        {"C", 3, 20, 20},
        {"A", 1, 5, 5},
        {"B", 2, 10, 10},
    };

    vector<string> expected_order = {"A", "B", "C"};

    for (Task& task : tasks) {
        task.remaining_time = task.execution_time;
    }

    for ( string expected : expected_order) {

        Task* rms = select_next_task(tasks, 3, SchedulingPolicy::RMS);
        Task* dm = select_next_task(tasks, 3, SchedulingPolicy::DMS);

        CHECK(rms == dm);
        CHECK(string(rms->id) == expected);

        rms->remaining_time = 0;

    }

    CHECK(select_next_task(tasks, 3, SchedulingPolicy::RMS) == nullptr);
    CHECK(select_next_task(tasks, 3, SchedulingPolicy::DMS) == nullptr);

}

TEST_CASE("Test for proper tie break and moving over already completed tasks that havent been re-released", "[tie_break]")
{
    SchedulingPolicy policies[] = {SchedulingPolicy::RMS, SchedulingPolicy::DMS};

    for (SchedulingPolicy policy : policies) {

        Task tasks[] = {
            {"B", 1, 10, 5},
            {"A", 2, 10, 5},
            {"C", 1, 10, 5},
        };

        for (Task& task : tasks) {
            task.remaining_time = task.execution_time;
        }

        Task* selected = select_next_task(tasks, 3, policy);

        CHECK(string(selected->id) == "A");

        selected->remaining_time = 0;
        selected = select_next_task(tasks, 3, policy);

        CHECK(string(selected->id) == "B");

    }
}

TEST_CASE("Test for the stopping of a current task if a higher priority task is released during its execution", "[preemptive_test]")
{
    SchedulingPolicy policies[] = {SchedulingPolicy::RMS, SchedulingPolicy::DMS};

    for (SchedulingPolicy policy : policies) {

        Task tasks[] = {
            {"A", 1, 4, 1},
            {"B", 5, 10, 10},
        };

        SimulationResult result = scheduler(tasks, 2, policy, false);

        CHECK(result.all_deadlines_met);
        CHECK(result.first_miss_time == -1);
        CHECK(result.first_missed_task == nullptr);
        CHECK(tasks[0].remaining_time == 0);
        CHECK(tasks[1].remaining_time == 0);

    }
}

/*
Function to help capture simultaed cpu utilization of paticular set of tasks. Adds together the percentages of how much each tasks execution
time takes up its realease time period.
*/
double calculate_utilization( Task tasks[], int task_count)
{
    double utilization = 0.0;
    
    for (int i = 0; i < task_count; i++) {
        utilization += static_cast<double>(tasks[i].execution_time) / tasks[i].period;
    }

    return utilization;
}

TEST_CASE("Metric collection of CPU utilization and deadline makes and misses", "[metrics]")
{
    ofstream output("../results.csv");
    REQUIRE(output.is_open());

    output << "algorithm,execution_time,b_deadline,utilization, all_deadlines_met,first_miss_time,first_missed_task\n";
    output << fixed << setprecision(6);

    int b_deadlines[] = {15, 8, 5};
    SchedulingPolicy policies[] = {SchedulingPolicy::RMS, SchedulingPolicy::DMS};
    
    for (int execution_time = 1; execution_time <= 5; execution_time++) {

        for (int b_deadline : b_deadlines) {

            Task tasks[] = {
                {"A", execution_time, 10, 10},
                {"B", execution_time, 15, b_deadline},
                {"C", execution_time, 20, 20},
            };

            double utilization = calculate_utilization(tasks, 3);

            for (SchedulingPolicy policy : policies) {

                const char* algorithm = (policy == SchedulingPolicy::RMS) ? "RMS" : "DMS";
                SimulationResult result = scheduler(tasks, 3, policy, false);

                output << algorithm << ',' << execution_time << ',' << b_deadline << ','<< utilization << ',' << (result.all_deadlines_met ? "true" : "false") << ',';

                if (result.all_deadlines_met) {
                    output << ',';
                }
                else {
                    output << result.first_miss_time << ',' << result.first_missed_task;
                }

                output << '\n';

            }
        }
    }

    output.close();

}