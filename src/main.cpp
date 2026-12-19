#include <Arduino.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

void setup() {
    Serial.begin(115200);

    dht.begin();

    Serial.println("DHT22 sensor initialized");
    Serial.println("MediVault is starting...");
}

 void readSensor(){
        float temperature = dht.readTemperature();
        float humidity = dht.readHumidity();

        if(isnan(temperature) || isnan(humidity)){
            Serial.println("failed to read from DHT sensor!");
            return;
        }

        Serial.print("Temperature: ");
        Serial.print(temperature);
        Serial.println(" °C");

        Serial.print("Humidity: ");
        Serial.print(humidity);
        Serial.println(" %");

    }

void loop() {
    Serial.println("System is running...");

    readSensor();
    delay(2000);
}
