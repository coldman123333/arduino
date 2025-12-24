#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Bluetooth setup (pins 3 & 4)
const int bluetoothTx = 3;
const int bluetoothRx = 4;
SoftwareSerial bleSerial(bluetoothTx, bluetoothRx);

// Barcode database
struct BarcodeData {
  const char* code;
  const char* name;
  const char* price;
};

BarcodeData database[] = {
  {"123456", "Apple", "£0.50"},
  {"234567", "Banana", "£0.30"},
  {"345678", "Orange", "£0.70"},
};

const int databaseSize = sizeof(database) / sizeof(database[0]);
const int displayTime = 3000;         // Show barcode info for 3 seconds
const unsigned long disconnectTime = 10000; // 10s timeout

bool bluetoothConnected = false;
unsigned long lastReceivedTime = 0;

String incomingBarcode = ""; // buffer for barcode characters

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Waiting for connection");

  bleSerial.begin(9600);
  Serial.begin(9600);
}

void loop() {
  // Pass-through for AT commands (optional)
  if (bleSerial.available()) {
    char c = bleSerial.read();
    Serial.write(c); // Show module output in Serial Monitor
    lastReceivedTime = millis();

    // If not yet connected, update LCD
    if (!bluetoothConnected) {
      bluetoothConnected = true;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Waiting for scan");
    }

    // Build barcode until newline
    if (c != '\n' && c != '\r') {
      incomingBarcode += c;
    } else if (incomingBarcode.length() > 0) {
      processBarcode(incomingBarcode);
      incomingBarcode = "";
    }
  }

  if (Serial.available()) {
    char c = Serial.read();
    bleSerial.write(c); // optional AT commands
  }

  // Handle disconnect
  if (bluetoothConnected && (millis() - lastReceivedTime > disconnectTime)) {
    bluetoothConnected = false;
    incomingBarcode = "";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Waiting for connection");
  }
}

// Function to check barcode and display
void processBarcode(String code) {
  code.trim();
  bool found = false;

  for (int i = 0; i < databaseSize; i++) {
    if (code.equals(database[i].code)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(database[i].name);
      lcd.setCursor(0, 1);
      lcd.print(database[i].price);
      found = true;
      break;
    }
  }

  if (!found) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Unknown barcode");
  }

  delay(displayTime);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Waiting for scan");
}
