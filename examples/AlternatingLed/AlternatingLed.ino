// Alternate every 250 ms while loop() remains available. Open Serial at 115200.
// Use the built-in LED when available; otherwise observe the Serial messages.
// Active-low LEDs make HIGH and LOW look reversed.
#include <MultiTaskLib.h>
MultiTask tasks(1);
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
    tasks.AddAlternantContinuous(250,
        []() { setLed(HIGH); },
        []() { setLed(LOW); });
}
void loop() { tasks.Update(); }
