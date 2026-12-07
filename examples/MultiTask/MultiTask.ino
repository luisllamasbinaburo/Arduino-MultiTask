// Run independent periodic work and LED alternation cooperatively.
// Open Serial Monitor at 115200 baud.
#include <MultiTaskLib.h>
MultiTask tasks(3);
void setup()
{
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    tasks.AddRepetitive(500,
        []() { Serial.println("Repetitive task"); }, 5,
        []() {
            tasks.AddSingle(500, []() { Serial.println("Completion follow-up"); });
        });
    tasks.AddAlternantContinuous(200,
        []() { digitalWrite(LED_BUILTIN, HIGH); },
        []() { digitalWrite(LED_BUILTIN, LOW); });
}
void loop()
{
    tasks.Update();
    // Put other short, non-blocking work here.
}
