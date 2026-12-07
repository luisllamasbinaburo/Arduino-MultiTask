// Toggle the built-in LED every 250 ms while loop() remains available.
// Some boards use an active-low LED, so HIGH and LOW may look reversed.
#include <MultiTaskLib.h>
MultiTask tasks(1);
void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    tasks.AddAlternantContinuous(250,
        []() { digitalWrite(LED_BUILTIN, HIGH); },
        []() { digitalWrite(LED_BUILTIN, LOW); });
}
void loop() { tasks.Update(); }
