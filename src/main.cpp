#include <Arduino.h>

void setup() {
    Serial.begin(115200);

    Serial.println("MediVault is starting...");
}

void loop() {
    Serial.println("System is running...");

    delay(2000);
}
