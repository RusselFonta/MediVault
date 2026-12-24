#include <Arduino.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

#define DHTPIN 4
#define DHTTYPE DHT22

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
#define Max_Medicines 10

DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Preferences preferences;

struct MedicineProfile {
    String name;
    String brand;
    String formulation;

    float minTemperature;
    float maxTemperature;
    float maxHumidity;

};

// storing medicine profile and available quantity
struct MedicineInventory {
    MedicineProfile profile;
    int quantity;
};

MedicineInventory medicines[Max_Medicines];
int medicineCount = 0;

int findMedicine(String medicineName, String brand, String formulation) {
    for(int i = 0 ; i < medicineCount; i++){
        if(medicines[i].profile.name.equalsIgnoreCase(medicineName) && medicines[i].profile.brand.equalsIgnoreCase(brand) && medicines[i].profile.formulation.equalsIgnoreCase(formulation)){
            return i;
        }
    }

    return -1;
}

void saveInventory();

// incrementing medicine quantity logic
void increaseQuantity(String medicineName, String brand, String formulation){
    int index = findMedicine(medicineName, brand , formulation);
    if( index == -1){
        Serial.println("Medicine not found!");
        return;
    }

    medicines[index].quantity++;
    saveInventory();
    Serial.println("Medicine quantity updated!");
    Serial.print("Medicine: ");
    Serial.println(medicines[index].profile.name);

    Serial.print("New quantity: ");
    Serial.println(medicines[index].quantity);
}

// Decrementing medicine quantity logic
void decreaseQuantity(String medicineName, String brand , String formulation){
    int index =findMedicine(medicineName, brand, formulation);
    if(index == -1){
        Serial.println("Medicine not found!");
        return;
    }

    if(medicines[index].quantity <= 0){
        Serial.println("No medecine available to remove!");
            return;
    }

    medicines[index].quantity--;
    saveInventory();
    Serial.println("Medicine quantity updated!");
    Serial.print("Medicine: ");
    Serial.println(medicines[index].profile.name);

    Serial.print("New quantity: ");
    Serial.println(medicines[index].quantity);

}

bool registerMedicine(MedicineProfile newMedicine, int initialQuantity)
{
    if (initialQuantity <= 0)
    {
        Serial.println("Invalid quantity! Enter a value greater than zero.");
        return false;
    }

    int index = findMedicine(
        newMedicine.name,
        newMedicine.brand,
        newMedicine.formulation
    );

    // If it exists, update its quantity
    if (index != -1)
    {
        medicines[index].quantity += initialQuantity;

        saveInventory();

        Serial.println("Existing medicine quantity updated!");
        return true;
    }

    // Check capacity only when registering a new medicine
    if (medicineCount >= Max_Medicines)
    {
        Serial.println("Medicine inventory is full!");
        return false;
    }

    // Register a new medicine
    medicines[medicineCount].profile = newMedicine;
    medicines[medicineCount].quantity = initialQuantity;

    medicineCount++;

    saveInventory();

    Serial.println("Medicine registered successfully!");
    return true;
};

// Display medicine inventory function
void displayMedicine()
{
    if (medicineCount == 0)
    {
        Serial.println("No medicine found in the inventory");
        return;
    }

    Serial.println();
    Serial.println("========== MEDICINE INVENTORY ==========");

    for (int i = 0; i < medicineCount; i++)
    {
        Serial.println();
        Serial.print("Medicine ");
        Serial.println(i + 1);

        Serial.print("Name: ");
        Serial.println(medicines[i].profile.name);

        Serial.print("Brand: ");
        Serial.println(medicines[i].profile.brand);

        Serial.print("Formulation: ");
        Serial.println(medicines[i].profile.formulation);

        Serial.print("Quantity: ");
        Serial.println(medicines[i].quantity);

        Serial.print("Minimum Temperature: ");
        Serial.print(medicines[i].profile.minTemperature);
        Serial.println(" C");

        Serial.print("Maximum Temperature: ");
        Serial.print(medicines[i].profile.maxTemperature);
        Serial.println(" C");

        Serial.print("Maximum Humidity: ");
        Serial.print(medicines[i].profile.maxHumidity);
        Serial.println(" %");

        Serial.println("----------------------------------------");
    }

    Serial.println("========== END OF INVENTORY ============");
}

void checkLowStock(){
    Serial.println("\n========== STOCK STATUS ============");
    for(int i =0 ; i < medicineCount; i++){
        if(medicines[i].quantity <= 5){
            Serial.print("WARNING: Low stock for ");
            Serial.println(medicines[i].profile.name);
        }else{
            Serial.print("Stock available: ");
            Serial.println(medicines[i].profile.name);
        }
    }

    Serial.println("=========================================");

}

// svae medicine inventory to esp32 flash storage
void saveInventory(){
    preferences.putInt("count", medicineCount);

    for(int i = 0; i < medicineCount; i++){

        String key = "name" + String(i);
        preferences.putString(key.c_str(), medicines[i].profile.name);

        String brandKey = "brand" + String(i);
        preferences.putString(brandKey.c_str(), medicines[i].profile.brand);

        String formulationKey = "formulation" + String(i);
        preferences.putString(formulationKey.c_str(), medicines[i].profile.formulation);

        String quantityKey = "quantity" + String(i);
        preferences.putInt(quantityKey.c_str(), medicines[i].quantity);

        String minTempKey = "minTemp" + String(i);
        String maxTempKey = "maxTemp" + String(i);
        String maxHumidityKey = "maxHum" + String(i);

        preferences.putFloat( minTempKey.c_str(), medicines[i].profile.minTemperature);
        preferences.putFloat(maxTempKey.c_str(), medicines[i].profile.maxTemperature);
        preferences.putFloat(maxHumidityKey.c_str(), medicines[i].profile.maxHumidity);

    }

    Serial.println("Medicine inventory saved successfully!");

    Serial.print("Saved medicine count: ");
    Serial.println(preferences.getInt("count", -1));
}

// creation of the diagnostic function
void checkStorageConditions(float temperature, float humidity){
    if(medicineCount == 0){
        Serial.println("No medicines available for storage diagnostics.");
        return;
    }

    Serial.println("\n========== STORAGE DIAGNOSTICS ==========");

    for(int i = 0; i < medicineCount; i++){

        bool temperatureWarning = false;
        bool humidityWarning = false;

        Serial.print("\nMedicine: ");
        Serial.println(medicines[i].profile.name);

        if(temperature < medicines[i].profile.minTemperature){
            Serial.println("Warning: Temperature is too low!");
            temperatureWarning = true;

        }else if(temperature > medicines[i].profile.maxTemperature){
            Serial.println("Warning: Temperature is too high");
            temperatureWarning = true;
        }

        if(humidity > medicines[i].profile.maxHumidity){
            Serial.println("Warning: Humidity is too high");
            humidityWarning = true;
        }

        if(!temperatureWarning && !humidityWarning){
            Serial.println("Storage condition are within configured limits");
        }

    }

     Serial.println("\n==========================================");

 }

// Load medicine inventory from ESP32 flash storage
void loadInventory(){
    medicineCount = preferences.getInt("count", 0);

    if(medicineCount <0 || medicineCount > Max_Medicines){
        Serial.println("Invalid saved medicine count!");
        medicineCount = 0;
    }

    Serial.print("Medicines loaded: ");
    Serial.println(medicineCount);

    for (int i = 0; i < medicineCount; i++)
{
    String nameKey = "name" + String(i);
    String brandKey = "brand" + String(i);
    String formulationKey = "formulation" + String(i);
    String quantityKey = "quantity" + String(i);

    medicines[i].profile.name =
        preferences.getString(nameKey.c_str(), "").c_str();

    medicines[i].profile.brand =
        preferences.getString(brandKey.c_str(), "").c_str();

    medicines[i].profile.formulation =
        preferences.getString(formulationKey.c_str(), "").c_str();

    medicines[i].quantity =
        preferences.getInt(quantityKey.c_str(), 0);

        String minTempKey = "minTemp" + String(i);
        String maxTempKey = "maxTemp" + String(i);
        String maxHumidityKey = "maxHum" + String(i);

        medicines[i].profile.minTemperature = preferences.getFloat(minTempKey.c_str(), 0.0);
        medicines[i].profile.maxTemperature = preferences.getFloat(maxTempKey.c_str(), 0.0);
        medicines[i].profile.maxHumidity = preferences.getFloat(maxHumidityKey.c_str(), 0.0);

}

}

void setup()
{
    Serial.begin(115200);

    if(!preferences.begin("MediVault", false)){
        Serial.println("Failed to initialize storage!");
        return;
    }

    Serial.println("Storage iniialized successfully!");

    loadInventory();
    displayMedicine();

    dht.begin();
    Wire.begin();

    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
    {
        Serial.println("the initialzation of the OLED failed!");
        while (true);
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("mediVault");
    display.println("system Starting");

    Serial.println("the OLED inittailization is success!");
    Serial.println("DHT22 sensor initialized");
    Serial.println("MediVault is starting...");

    display.display();

}

void readSensor()
{
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (isnan(temperature) || isnan(humidity))
    {
        Serial.println("failed to read from DHT sensor!");

        display.clearDisplay();
        display.setCursor(0,0);
        display.println("MediVault");
        display.println("Sensor Error!");
        display.display();
        return;
    }

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" °C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    // OlED display
    display.clearDisplay();
    display.setCursor(0,0);
    display.setTextSize(1);
    display.println("MediVault Monitoring");
    display.println("--------------------");

    display.print("Temperature: ");
    display.print(temperature,1);
    display.println(" °C");

    display.print("Humidity: ");
    display.print(humidity,1);
    display.println(" %");

    display.display();

}

void loop()
{
    Serial.println("System is running...");

    readSensor();
    delay(2000);
}
