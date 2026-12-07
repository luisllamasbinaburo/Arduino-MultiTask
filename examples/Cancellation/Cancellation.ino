// Keep the returned zero-based slot to cancel a repeating task.
#include <MultiTaskLib.h>
MultiTask tasks(2);
uint8_t heartbeatId = MultiTask::InvalidTask;
void setup()
{
    Serial.begin(115200);
    heartbeatId = tasks.AddContinuous(500, []() { Serial.println("Heartbeat"); });
    tasks.AddDelay(2200, []() {
        tasks.CancelTask(heartbeatId);
        heartbeatId = MultiTask::InvalidTask;
        Serial.println("Heartbeat cancelled");
    });
}
void loop() { tasks.Update(); }
