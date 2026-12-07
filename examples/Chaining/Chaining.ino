// Completion frees its slot before the callback: capacity one is enough.
// Open Serial Monitor at 115200 baud. No external hardware is needed.
#include <MultiTaskLib.h>
MultiTask tasks(1);
void setup()
{
    Serial.begin(115200);
    tasks.AddRepetitive(500,
        []() { Serial.println("Reading"); }, 3,
        []() {
            Serial.println("Readings complete");
            tasks.AddDelay(1000, []() { Serial.println("Follow-up complete"); });
        });
}
void loop() { tasks.Update(); }
