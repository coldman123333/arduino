#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include <ThreeWire.h>
#include <RtcDS1302.h>

// ---------- PINS ----------
#define LED_BLUE   4
#define LED_GREEN  3
#define LED_RED    2

#define BUTTON_PIN 9
#define PIR_PIN 10
#define TOUCH_PIN 12
#define BUZZER_PIN 11

// ---------- LCD ----------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------- OLED ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------- RTC ----------
ThreeWire myWire(6, 7, 8);
RtcDS1302<ThreeWire> Rtc(myWire);

// ---------- STATES ----------
enum SystemState {
  NORMAL,
  ARMING,
  ARMED,
  DISARMING,
  ALARM
};

SystemState state = NORMAL;

// ---------- TIMING ----------
unsigned long stateStartTime;
unsigned long ledTimer;
unsigned long buzzerTimer;
bool ledBlinkState;

const unsigned long COUNTDOWN_TIME = 10000;

// ---------- BUZZER ----------
int buzzerFreq = 700;
bool buzzerUp = true;

// ---------- LED HELPERS ----------
void allLEDsOff() {
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_BLUE, LOW);
}

void greenLED() {
  allLEDsOff();
  digitalWrite(LED_GREEN, HIGH);
}

void redLED() {
  allLEDsOff();
  digitalWrite(LED_RED, HIGH);
}

void orangeLED() {
  allLEDsOff();
  digitalWrite(LED_RED, HIGH);
  digitalWrite(LED_GREEN, HIGH);
}

void flashLED(void (*colorFunc)()) {
  if (millis() - ledTimer > 500) {
    ledTimer = millis();
    ledBlinkState = !ledBlinkState;
    if (ledBlinkState) colorFunc();
    else allLEDsOff();
  }
}

// ---------- BUZZER HELPERS ----------
void buzzerOff() {
  noTone(BUZZER_PIN);
}

void buzzerCountdownBeep(int secondsLeft) {
  if (millis() - buzzerTimer > 1000) {
    buzzerTimer = millis();

    if (secondsLeft > 3) {
      tone(BUZZER_PIN, 1200, 120);
    } else {
      tone(BUZZER_PIN, 2200, 250);
    }
  }
}

void buzzerAlarmSweep() {
  if (millis() - buzzerTimer > 20) {
    buzzerTimer = millis();

    tone(BUZZER_PIN, buzzerFreq);

    if (buzzerUp) buzzerFreq += 25;
    else buzzerFreq -= 25;

    if (buzzerFreq >= 2200) buzzerUp = false;
    if (buzzerFreq <= 600) buzzerUp = true;
  }
}

// ---------- DISPLAY ----------
void oledMessage(const char* msg) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(0, 20);
  display.println(msg);
  display.display();
}

void showTimeOnly() {
  RtcDateTime now = Rtc.GetDateTime();

  lcd.clear();
  lcd.setCursor(0, 0);

  if (now.Hour() < 10) lcd.print('0');
  lcd.print(now.Hour()); lcd.print(':');
  if (now.Minute() < 10) lcd.print('0');
  lcd.print(now.Minute()); lcd.print(':');
  if (now.Second() < 10) lcd.print('0');
  lcd.print(now.Second());

  lcd.setCursor(0, 1);
  lcd.print("SECURITY SYSTEM");
}

void showCountdown(const char* msg) {
  int remaining = 10 - (millis() - stateStartTime) / 1000;
  if (remaining < 0) remaining = 0;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(msg);
  lcd.setCursor(0, 1);
  lcd.print(remaining);
  lcd.print("s");

  oledMessage(msg);
  buzzerCountdownBeep(remaining);
}

// ---------- SETUP ----------
void setup() {
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  lcd.init();
  lcd.backlight();

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  Rtc.Begin();
  Rtc.SetIsWriteProtected(false);
  if (!Rtc.GetIsRunning()) Rtc.SetIsRunning(true);
}

// ---------- LOOP ----------
void loop() {
  bool buttonPressed = digitalRead(BUTTON_PIN) == LOW;
  bool touchPressed  = digitalRead(TOUCH_PIN) == HIGH;

  // MASTER OVERRIDE
  if (touchPressed) {
    state = NORMAL;
    buzzerOff();
  }

  switch (state) {

    case NORMAL:
      greenLED();
      buzzerOff();
      showTimeOnly();
      oledMessage("READY");
      if (buttonPressed) {
        state = ARMING;
        stateStartTime = millis();
      }
      break;

    case ARMING:
      flashLED(orangeLED);
      showCountdown("ARMING");
      if (millis() - stateStartTime >= COUNTDOWN_TIME) {
        buzzerOff();
        state = ARMED;
      }
      break;

    case ARMED:
      redLED();
      buzzerOff();
      lcd.clear();
      lcd.print("ARMED");
      oledMessage("ARMED");
      if (digitalRead(PIR_PIN) == HIGH) {
        state = DISARMING;
        stateStartTime = millis();
      }
      break;

    case DISARMING:
      orangeLED();
      showCountdown("DISARM");
      if (buttonPressed || touchPressed) {
        buzzerOff();
        state = NORMAL;
      }
      if (millis() - stateStartTime >= COUNTDOWN_TIME) {
        buzzerOff();
        state = ALARM;
      }
      break;

    case ALARM:
      flashLED(redLED);
      lcd.clear();
      lcd.print("ALARM");
      oledMessage("ALARM");
      buzzerAlarmSweep();
      break;
  }
}
