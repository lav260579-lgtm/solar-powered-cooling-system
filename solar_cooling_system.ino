#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>

// Pin configuration
#define DHTPIN 2
#define DHTTYPE DHT22
#define RELAY_PIN 8
#define PELTIER_PIN 9

// Relay module is active LOW (swap LOW/HIGH if yours is active HIGH)
#define RELAY_ON LOW
#define RELAY_OFF HIGH

// Temperature thresholds for cooling (in °C)
const float TEMP_ON  = 30.0; // Turn Peltier ON at or above this temperature
const float TEMP_OFF = 22.0; // Turn Peltier OFF at or below this temperature

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long previousMillis = 0;
const unsigned long interval = 2000; // DHT22 read interval (2 seconds)

int errorCount = 0;
const int maxErrors = 3;
bool inErrorState = false;
bool peltierOn = false;

void setup() {
  Serial.begin(9600);

  pinMode(PELTIER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  // Ensure both start OFF
  digitalWrite(PELTIER_PIN, LOW);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  dht.begin();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("SOLAR COOLING");
  lcd.setCursor(0, 1);
  lcd.print("SYSTEM STARTING");

  delay(2000);

  // Start hot-side fan first and allow DHT22 to stabilize
  digitalWrite(RELAY_PIN, RELAY_ON);
  delay(1000);

  lcd.clear();
  Serial.println("Cooling System Started");

  previousMillis = millis();
}

void loop() {
  if (millis() - previousMillis >= interval) {
    previousMillis = millis();

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    // Check for failed sensor read
    if (isnan(temperature) || isnan(humidity)) {
      errorCount++;
      Serial.print("DHT22 read failed (");
      Serial.print(errorCount);
      Serial.println(")");

      if (errorCount >= maxErrors) {
        // Safety shutoff for Peltier, keep hot-side fan ON
        peltierOn = false;
        digitalWrite(PELTIER_PIN, LOW);
        digitalWrite(RELAY_PIN, RELAY_ON);

        if (!inErrorState) {
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("DHT22 ERROR!");
          lcd.setCursor(0, 1);
          lcd.print("PELTIER OFF");
          inErrorState = true;
        }
      }
      return;
    }

    // Valid reading -> reset error state
    errorCount = 0;
    if (inErrorState) {
      lcd.clear();
      inErrorState = false;
    }

    // Automatic cooling control with hysteresis
    if (temperature >= TEMP_ON) {
      peltierOn = true;
    } else if (temperature <= TEMP_OFF) {
      peltierOn = false;
    }

    digitalWrite(PELTIER_PIN, peltierOn ? HIGH : LOW);
    digitalWrite(RELAY_PIN, RELAY_ON); // Keep hot-side fan ON

    // Row 0: Temperature and Humidity (fits cleanly in 16 chars)
    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temperature, 1);
    lcd.print((char)223);
    lcd.print("C ");
    lcd.print("H:");
    lcd.print(humidity, 0);
    lcd.print("%  ");

    // Row 1: Peltier ON / OFF message
    lcd.setCursor(0, 1);
    lcd.print("Peltier: ");
    lcd.print(peltierOn ? "ON     " : "OFF    ");

    // Laptop Serial Monitor (9600 baud)
    Serial.print("Temperature: ");
    Serial.print(temperature, 1);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity, 0);
    Serial.print(" % | Peltier: ");
    Serial.println(peltierOn ? "ON" : "OFF");
  }
}
