// Print a message every second without blocking loop(). USB only.
#include <MultiTaskLib.h>
MultiTask tasks(1);
void setup()
{
    Serial.begin(115200);
    const uint8_t id = tasks.AddContinuous(1000, []() { Serial.println("One second"); });
    if (id == MultiTask::InvalidTask) Serial.println("Could not schedule task");
}
void loop() { tasks.Update(); }
