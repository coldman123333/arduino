#include <LiquidCrystal_I2C.h>

const int echoPin = 3;
const int trigPin = 4;
const int red = 8;
const int grn = 10;
const int ylw = 9;
LiquidCrystal_I2C lcd(0x27, 16, 2);
const float DETECT_DISTANCE = 20.0; // cm

unsigned long lastBlink = 0;
const unsigned long BLINK_INTERVAL = 150;
bool greenState = false;

void setup() {
  Serial.begin(9600);
  lcd.init();       // initialize the LCD
  lcd.clear();      // clear the LCD display
  lcd.backlight();  // Make sure backlight is on
  pinMode(red, OUTPUT);
  pinMode(grn, OUTPUT);
  pinMode(ylw, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(trigPin, OUTPUT);
  Serial.println("Ultrasonic sensor ready");
}

void loop() {
  float distance = readDistance();

  if (distance < 0) {
    Serial.println("Object too far or too close");
    lcd.setCursor(4, 0);
    lcd.clear();
    lcd.print("OBJECT TOO CLOSE");
    lcd.setCursor(4, 1);
    lcd.print("OR TOO FAR");
    digitalWrite(ylw, HIGH);
    digitalWrite(red, LOW);
    digitalWrite(grn, LOW);
    greenState = false;
  } else {
    lcd.setCursor(4, 0);
    lcd.clear();
    Serial.print(distance);
    Serial.print(" cm");
    lcd.print(distance);
    lcd.print(" cm");

    bool visible = (distance > 0 && distance <= DETECT_DISTANCE);

    if (visible) {
      digitalWrite(ylw, LOW);
      digitalWrite(red, LOW);

      // non-blocking blink
      if (millis() - lastBlink >= BLINK_INTERVAL) {
        lastBlink = millis();
        greenState = !greenState;
        digitalWrite(grn, greenState);
      }
      lcd.setCursor(0, 1);
      lcd.print("OBJECT DETECTED!");
      Serial.print("  -> OBJECT DETECTED");
    } else {
      digitalWrite(ylw, LOW);
      digitalWrite(red, HIGH);
      digitalWrite(grn, LOW);
      greenState = false;
    }

    Serial.println();
  }

  delay(50); // small delay for stability
}

float readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // timeout safety
  if (duration == 0) return -1; // no echo or out of range

  return duration / 58.0;
}
