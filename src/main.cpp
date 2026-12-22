#include <Arduino.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define DHTPIN 4
#define DHTTYPE DHT22

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
#define Max_Medicines 10

DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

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

// incrementing medicine quantity logic
void increaseQuantity(String medicineName, String brand, String formulation){
    int index = findMedicine(medicineName, brand , formulation);
    if( index == -1){
        Serial.println("Medicine not found!");
        return;
    }

    medicines[index].quantity++;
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

void setup()
{
    Serial.begin(115200);

    dht.begin();
    Wire.begin();

    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
    {
        Serial.println("the initialzation of the OLED failed!");
        while (true)
            ;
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

    // Temporary inventory test
MedicineProfile paracetamol = {
    "Paracetamol",
    "GenMed",
    "Tablet",
    0.0,
    0.0,
    0.0
};

registerMedicine(paracetamol, 20);
registerMedicine(paracetamol, 5);

increaseQuantity("Paracetamol", "GenMed", "Tablet");
decreaseQuantity("Paracetamol", "GenMed", "Tablet");

// Test 4: Reduce quantity to zero
for (int i = 0; i < 25; i++)
{
    decreaseQuantity("Paracetamol", "GenMed", "Tablet");
}

// Try removing one more
decreaseQuantity("Paracetamol", "GenMed", "Tablet");

checkLowStock();
displayMedicine();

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
