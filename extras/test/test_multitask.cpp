#include <MultiTaskLib.h>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
static uint32_t clockMillis = 0;
unsigned long millis() { return clockMillis; }
static size_t checks = 0;
static std::string events;
static MultiTask* scheduler = nullptr;
static uint8_t taskId = MultiTask::InvalidTask;
static uint8_t otherId = MultiTask::InvalidTask;
static void check(bool result)
{
    ++checks;
    if (!result) { std::cerr << "Failed check " << checks << '\n'; std::exit(1); }
}
static void first() { events += 'A'; }
static void second() { events += 'B'; }
static void complete() { events += 'C'; }
static void chain()
{
    events += 'C';
    check(scheduler->AddSingle(0, second) != MultiTask::InvalidTask);
    scheduler->Update();
}
static void cancelSelf() { events += 'S'; scheduler->CancelTask(taskId); }
static void replaceOther()
{
    events += 'R';
    scheduler->CancelTask(otherId);
    check(scheduler->AddSingle(0, second) == otherId);
}
static void replaceSelf()
{
    events += 'R';
    scheduler->CancelTask(taskId);
    check(scheduler->AddSingle(0, second) == taskId);
}
static MultiTask* replacement = nullptr;
static void assignDuringAction()
{
    events += 'X';
    *scheduler = *replacement;
    scheduler->Update();
}
static void timingAndSlots()
{
    clockMillis = 10; events.clear();
    MultiTask tasks(3);
    check(tasks.Capacity() == 3 && tasks.Count() == 0 && tasks.IsEmpty());
    check(tasks.AddSingle(100, first) == 0);
    clockMillis = 109; tasks.Update(); check(events.empty());
    clockMillis = 117; tasks.Update(); check(events == "A" && tasks.IsEmpty());
    check(tasks.AddSingle(-1, first) == MultiTask::InvalidTask);
    check(tasks.AddContinuous(50, first) == 0);
    check(tasks.AddContinuous(50, second) == 1);
    check(tasks.AddContinuous(50, complete) == 2);
    check(tasks.IsFull() && tasks.AddDelay(1, complete) == MultiTask::InvalidTask);
    tasks.CancelTask(1); tasks.CancelTask(1); tasks.CancelTask(255);
    check(tasks.Count() == 2);
    check(tasks.AddDelay(50, complete) == 1);
    clockMillis += 60; tasks.Update();
    check(events == "AACC" && tasks.Count() == 2);
    tasks.CancelTask(0); tasks.CancelTask(2); check(tasks.IsEmpty());
    MultiTask empty(0);
    check(empty.IsFull() && empty.IsEmpty() && empty.AddSingle(0, first) == 255);
    empty.CancelTask(0); empty.Update();
    MultiTask maximum(255);
    for (unsigned int i = 0; i < 255; ++i)
        check(maximum.AddDelay(1, nullptr) == static_cast<uint8_t>(i));
    check(maximum.Count() == 255 && maximum.AddDelay(1, nullptr) == 255);
    ++clockMillis; maximum.Update(); check(maximum.IsEmpty());
}
static void repetitionsAndWrap()
{
    clockMillis = UINT32_MAX - 5; events.clear();
    MultiTask tasks(2);
    check(tasks.AddAlternant(10, first, second, 3, complete) == 0);
    clockMillis = UINT32_MAX; tasks.Update(); check(events.empty());
    clockMillis = 3; tasks.Update(); check(events.empty());
    clockMillis = 5; tasks.Update(); check(events == "A");
    clockMillis = 25; tasks.Update(); check(events == "AB");
    tasks.Update(); check(events == "AB");
    clockMillis = 35; tasks.Update(); check(events == "ABAC" && tasks.IsEmpty());
    events.clear();
    tasks.AddRepetitive(2, first, 2, complete);
    clockMillis += 2; tasks.Update(); clockMillis += 2; tasks.Update();
    check(events == "AAC" && tasks.IsEmpty());
    events.clear();
    tasks.AddDelay(3, complete);
    clockMillis += 3; tasks.Update(); check(events == "C");
    events.clear();
    taskId = tasks.AddAlternantContinuous(0, first, second, complete);
    tasks.Update(); tasks.Update(); tasks.Update();
    check(events == "ABA"); tasks.CancelTask(taskId); check(events == "ABA");
    taskId = tasks.AddRepetitive(0, first, 0);
    tasks.Update(); tasks.Update(); check(events == "ABAAA"); tasks.CancelTask(taskId);
    clockMillis = UINT32_MAX - 2; events.clear();
    tasks.AddSingle(std::numeric_limits<int>::max(), first);
    tasks.Update(); check(events.empty());
    clockMillis += static_cast<uint32_t>(std::numeric_limits<int>::max());
    tasks.Update(); check(events == "A");
    events.clear();
    tasks.AddAlternant(1, nullptr, second, 4);
    for (int i = 0; i < 4; ++i) { ++clockMillis; tasks.Update(); }
    check(events == "BB" && tasks.IsEmpty());
}
static void mutationAndCopy()
{
    clockMillis = 0; events.clear();
    MultiTask tasks(1); scheduler = &tasks;
    tasks.AddSingle(0, first, chain);
    tasks.Update(); check(events == "AC" && tasks.Count() == 1);
    tasks.Update(); check(events == "ACB" && tasks.IsEmpty());
    events.clear(); taskId = tasks.AddContinuous(0, cancelSelf, complete);
    tasks.Update(); check(events == "S" && tasks.IsEmpty());
    events.clear(); taskId = tasks.AddRepetitive(0, replaceSelf, 2);
    tasks.Update(); check(events == "R" && tasks.Count() == 1);
    tasks.Update(); check(events == "RB" && tasks.IsEmpty());
    MultiTask pair(2); scheduler = &pair; events.clear();
    taskId = pair.AddContinuous(0, replaceOther);
    otherId = pair.AddSingle(0, first);
    pair.Update(); check(events == "R" && pair.Count() == 2);
    pair.CancelTask(taskId); pair.Update(); check(events == "RB");
    clockMillis = 100; events.clear();
    MultiTask source(3);
    source.AddAlternant(10, first, second, 2, complete);
    source.AddSingle(20, second); source.CancelTask(1);
    MultiTask copied(source), assigned(1);
    assigned = source;
    MultiTask& alias = assigned; assigned = alias;
    source.CancelTask(0);
    clockMillis = 110; copied.Update(); assigned.Update();
    clockMillis = 120; copied.Update(); assigned.Update();
    check(events == "AABCBC" && copied.IsEmpty() && assigned.IsEmpty());
    check(source.IsEmpty() && assigned.Capacity() == 3);
    MultiTask detached = []() { MultiTask local(1); local.AddSingle(0, first); return MultiTask(local); }();
    detached.Update(); check(events == "AABCBCA");
    events.clear();
    MultiTask incoming(2); incoming.AddSingle(0, second);
    replacement = &incoming; scheduler = &tasks;
    tasks.AddContinuous(0, assignDuringAction);
    tasks.Update(); check(events == "X" && tasks.Count() == 1);
    tasks.Update(); check(events == "XB" && tasks.IsEmpty());
}
static void randomizedReference()
{
    // Independent absolute-time reference crosses the Arduino clock boundary.
    struct Expected { bool active; uint64_t due; int interval; unsigned int remaining; bool alternating; char action; };
    std::vector<Expected> model(7, {false, 0, 0, 0, false, 'A'});
    MultiTask tasks(7);
    uint64_t absoluteTime = UINT32_MAX - 500;
    uint32_t random = 1729;
    for (int step = 0; step < 5000; ++step)
    {
        random = random * UINT32_C(1664525) + UINT32_C(1013904223);
        clockMillis = static_cast<uint32_t>(absoluteTime);
        const unsigned int operation = random % 4;
        if (operation <= 1)
        {
            const int interval = static_cast<int>((random >> 8) % 50);
            const unsigned int remaining = (random >> 16) % 5;
            const bool alternating = operation == 1;
            const uint8_t actual = alternating
                ? tasks.AddAlternant(interval, first, second, remaining)
                : tasks.AddRepetitive(interval, first, remaining);
            uint8_t expected = MultiTask::InvalidTask;
            for (size_t i = 0; i < model.size(); ++i)
                if (!model[i].active) { expected = static_cast<uint8_t>(i); break; }
            check(actual == expected);
            if (expected != MultiTask::InvalidTask)
                model[expected] = {true, absoluteTime + static_cast<unsigned int>(interval), interval, remaining, alternating, 'A'};
        }
        else if (operation == 2)
        {
            const uint8_t slot = static_cast<uint8_t>((random >> 8) % 9);
            tasks.CancelTask(slot);
            if (slot < model.size()) model[slot].active = false;
        }
        std::string expectedEvents;
        size_t active = 0;
        for (Expected& task : model)
        {
            if (task.active && absoluteTime >= task.due)
            {
                expectedEvents += task.action;
                if (task.remaining == 1) task.active = false;
                else
                {
                    if (task.remaining > 1) --task.remaining;
                    task.due = absoluteTime + static_cast<unsigned int>(task.interval);
                    if (task.alternating) task.action = task.action == 'A' ? 'B' : 'A';
                }
            }
            if (task.active) ++active;
        }
        events.clear(); tasks.Update();
        check(events == expectedEvents);
        check(tasks.Count() == active);
        absoluteTime += (random >> 24) % 30;
    }
}
int main()
{
    timingAndSlots(); repetitionsAndWrap(); mutationAndCopy(); randomizedReference();
    std::cout << "Passed " << checks << " checks.\n";
}
