/* Copyright (c) 2017 Luis Llamas (www.luisllamas.es).
 * Licensed under Apache-2.0; see LICENSE.
 * Updated in 1.0.2: reliable timing, task slots and callback-safe lifecycle.
 */
#ifndef MULTITASKLIB_H
#define MULTITASKLIB_H
#include <stdint.h>
typedef void (*Action)();
typedef struct
{
    uint32_t time;
    uint32_t trigger;
    unsigned int repetitions;
    Action action;
    Action alternateAction;
    Action next; // Retained for source compatibility; not used by the scheduler.
    Action callback;
    bool ready;
    bool alternating;
} Task, *TaskRef;

class MultiTask
{
public:
    static const uint8_t InvalidTask = 255;
    MultiTask(uint8_t capacity);
    MultiTask(const MultiTask& other);
    MultiTask& operator=(const MultiTask& other);
    ~MultiTask();
    uint8_t Capacity() const;
    uint8_t Count() const;
    // Milliseconds, from 0 to INT_MAX on the target board.
    // Return a zero-based slot, or InvalidTask if full, negative or out of memory.
    uint8_t AddDelay(int time, Action callback);
    uint8_t AddSingle(int time, Action action);
    uint8_t AddSingle(int time, Action action, Action callback);
    uint8_t AddRepetitive(int time, Action action, unsigned int repetitions);
    uint8_t AddRepetitive(int time, Action action, unsigned int repetitions, Action callback);
    uint8_t AddContinuous(int time, Action action);
    uint8_t AddContinuous(int time, Action action, Action callback);
    uint8_t AddAlternant(int time, Action action, Action alternateAction, unsigned int repetitions);
    uint8_t AddAlternant(int time, Action action, Action alternateAction, unsigned int repetitions, Action callback);
    uint8_t AddAlternantContinuous(int time, Action action, Action alternateAction);
    uint8_t AddAlternantContinuous(int time, Action action, Action alternateAction, Action callback);
    // New tasks run no earlier than the next Update. Recursive Update is ignored.
    void Update();
    // Cancellation does not invoke callbacks; invalid or empty slots are ignored.
    void CancelTask(uint8_t index);
    bool IsFull() const;
    bool IsEmpty() const;
private:
    TaskRef* _tasks;
    uint8_t _capacity;
    uint8_t _count;
    bool _updating;
    uint8_t addTask(int time, Action action, Action alternateAction, unsigned int repetitions, Action callback);
    void removeTask(uint8_t index);
};
#endif
