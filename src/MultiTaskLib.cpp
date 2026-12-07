/* Copyright (c) 2017 Luis Llamas (www.luisllamas.es).
 * Licensed under Apache-2.0; see LICENSE.
 * Updated in 1.0.2: reliable timing, task slots and callback-safe lifecycle.
 */
#include "MultiTaskLib.h"
#include <Arduino.h>
#include <new>
const uint8_t MultiTask::InvalidTask;
MultiTask::MultiTask(uint8_t capacity)
    : _tasks(capacity ? new (std::nothrow) TaskRef[capacity] : nullptr),
      _capacity(_tasks ? capacity : 0), _count(0), _updating(false)
{
    for (uint8_t index = 0; index < _capacity; ++index) _tasks[index] = nullptr;
}
MultiTask::MultiTask(const MultiTask& other) : MultiTask(other._capacity)
{
    for (uint8_t index = 0; index < _capacity; ++index)
    {
        if (!other._tasks[index]) continue;
        _tasks[index] = new (std::nothrow) Task(*other._tasks[index]);
        if (!_tasks[index])
        {
            for (uint8_t slot = 0; slot < _capacity; ++slot) removeTask(slot);
            delete[] _tasks;
            _tasks = nullptr;
            _capacity = 0;
            break;
        }
        _tasks[index]->ready = false;
        ++_count;
    }
}
MultiTask& MultiTask::operator=(const MultiTask& other)
{
    if (this != &other)
    {
        MultiTask copy(other);
        TaskRef* tasks = _tasks;
        const uint8_t capacity = _capacity;
        const uint8_t count = _count;
        _tasks = copy._tasks; _capacity = copy._capacity; _count = copy._count;
        copy._tasks = tasks; copy._capacity = capacity; copy._count = count;
        // Preserve the recursion guard when assigning inside an action.
    }
    return *this;
}
MultiTask::~MultiTask()
{
    for (uint8_t index = 0; index < _capacity; ++index) removeTask(index);
    delete[] _tasks;
}
uint8_t MultiTask::Capacity() const { return _capacity; }
uint8_t MultiTask::Count() const { return _count; }
bool MultiTask::IsFull() const { return _count >= _capacity; }
bool MultiTask::IsEmpty() const { return _count == 0; }
uint8_t MultiTask::AddDelay(int time, Action callback)
{ return addTask(time, nullptr, nullptr, 1, callback); }
uint8_t MultiTask::AddSingle(int time, Action action)
{ return addTask(time, action, nullptr, 1, nullptr); }
uint8_t MultiTask::AddSingle(int time, Action action, Action callback)
{ return addTask(time, action, nullptr, 1, callback); }
uint8_t MultiTask::AddRepetitive(int time, Action action, unsigned int repetitions)
{ return addTask(time, action, nullptr, repetitions, nullptr); }
uint8_t MultiTask::AddRepetitive(int time, Action action, unsigned int repetitions, Action callback)
{ return addTask(time, action, nullptr, repetitions, callback); }
uint8_t MultiTask::AddContinuous(int time, Action action)
{ return addTask(time, action, nullptr, 0, nullptr); }
uint8_t MultiTask::AddContinuous(int time, Action action, Action callback)
{ return addTask(time, action, nullptr, 0, callback); }
uint8_t MultiTask::AddAlternant(int time, Action action, Action alternateAction, unsigned int repetitions)
{ return addTask(time, action, alternateAction, repetitions, nullptr); }
uint8_t MultiTask::AddAlternant(int time, Action action, Action alternateAction, unsigned int repetitions, Action callback)
{ return addTask(time, action, alternateAction, repetitions, callback); }
uint8_t MultiTask::AddAlternantContinuous(int time, Action action, Action alternateAction)
{ return addTask(time, action, alternateAction, 0, nullptr); }
uint8_t MultiTask::AddAlternantContinuous(int time, Action action, Action alternateAction, Action callback)
{ return addTask(time, action, alternateAction, 0, callback); }
uint8_t MultiTask::addTask(int time, Action action, Action alternateAction,
                         unsigned int repetitions, Action callback)
{
    if (time < 0 || IsFull()) return InvalidTask;
    for (uint8_t index = 0; index < _capacity; ++index)
    {
        if (_tasks[index]) continue;
        TaskRef task = new (std::nothrow) Task();
        if (!task) return InvalidTask;
        task->time = static_cast<uint32_t>(time);
        task->trigger = static_cast<uint32_t>(millis()) + task->time;
        task->action = action; task->alternateAction = alternateAction;
        task->repetitions = repetitions; task->callback = callback;
        task->ready = false;
        task->alternating = alternateAction != nullptr;
        _tasks[index] = task;
        ++_count;
        return index;
    }
    return InvalidTask;
}
void MultiTask::removeTask(uint8_t index)
{
    if (index >= _capacity || !_tasks[index]) return;
    delete _tasks[index];
    _tasks[index] = nullptr;
    --_count;
}
void MultiTask::CancelTask(uint8_t index) { removeTask(index); }
void MultiTask::Update()
{
    if (_updating) return;
    _updating = true;
    // Only tasks present at entry are eligible; callback-created tasks wait.
    for (uint8_t index = 0; index < _capacity; ++index)
        if (_tasks[index]) _tasks[index]->ready = true;
    for (uint8_t index = 0; index < _capacity; ++index)
    {
        TaskRef task = _tasks[index];
        if (!task || !task->ready) continue;
        task->ready = false;
        const uint32_t now = static_cast<uint32_t>(millis());
        // Modular deadline comparison; check at least every 2^31 milliseconds.
        if (static_cast<uint32_t>(now - task->trigger) > UINT32_C(0x7fffffff)) continue;
        const Action action = task->action;
        const bool finished = task->repetitions == 1;
        const Action callback = finished ? task->callback : nullptr;
        if (finished)
            removeTask(index); // Capacity is free before invoking user code.
        else
        {
            if (task->repetitions > 1) --task->repetitions;
            task->trigger = now + task->time;
            if (task->alternating)
            {
                task->action = task->alternateAction;
                task->alternateAction = action;
            }
        }
        // User code may cancel, replace or assign tasks. Never access task again.
        if (action) action();
        if (callback) callback();
    }
    _updating = false;
}
