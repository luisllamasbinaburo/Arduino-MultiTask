// Run independent periodic work and LED alternation cooperatively.
// Open Serial Monitor at 115200 baud.
// Use the built-in LED when available; otherwise observe the Serial messages.
#include <MultiTaskLib.h>
MultiTask tasks(3);
void setLed(uint8_t level)
{
#if defined(LED_BUILTIN)
    digitalWrite(LED_BUILTIN, level);
#endif
    Serial.println(level == HIGH ? "LED HIGH" : "LED LOW");
}
void setup()
{
    Serial.begin(115200);
#if defined(LED_BUILTIN)
    pinMode(LED_BUILTIN, OUTPUT);
#endif
    tasks.AddRepetitive(500,
        []() { Serial.println("Repetitive task"); }, 5,
        []() {
            tasks.AddSingle(500, []() { Serial.println("Completion follow-up"); });
        });
    tasks.AddAlternantContinuous(200,
        []() { setLed(HIGH); },
        []() { setLed(LOW); });
}
void loop()
{
    tasks.Update();
    // Put other short, non-blocking work here.
}
