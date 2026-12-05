#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>

#define DHTPIN 2
#define DHTTYPE DHT22
#define RELAY_PIN 8
#define PELTIER_PIN 9

#define RELAY_ON LOW
#define RELAY_OFF HIGH

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long previousMillis = 0;
const unsigned long interval = 2000;
int errorCount = 0;
bool inErrorState = false;

void setup() {
  Serial.begin(9600);
  pinMode(PELTIER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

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

  // Start fan first
  digitalWrite(RELAY_PIN, RELAY_ON);
  delay(1000);

  // Start Peltier and let power settle before first DHT read
  digitalWrite(PELTIER_PIN, HIGH);
  delay(1500);

  lcd.clear();
  previousMillis = millis();
}

void loop() {
  if (millis() - previousMillis >= interval) {
    previousMillis = millis();

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (isnan(temperature) || isnan(humidity)) {
      errorCount++;
      Serial.print("DHT22 failed attempt: ");
      Serial.println(errorCount);

      if (errorCount >= 3) {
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

    errorCount = 0;
    if (inErrorState) {
      lcd.clear();
      inErrorState = false;
    }

    digitalWrite(PELTIER_PIN, HIGH);
    digitalWrite(RELAY_PIN, RELAY_ON);

    lcd.setCursor(0, 0);
    lcd.print("Temp:");
    lcd.print(temperature, 1);
    lcd.print((char)223);
    lcd.print("C   ");

    lcd.setCursor(0, 1);
    lcd.print("Humidity:");
    lcd.print(humidity, 0);
    lcd.print("%   ");

    Serial.print("Temp: ");
    Serial.print(temperature, 1);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity, 0);
    Serial.println(" %");
  }
}
