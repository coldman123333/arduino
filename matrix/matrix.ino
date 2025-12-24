#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// ---------- OLED Setup ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------- LCD Setup ----------
LiquidCrystal_I2C lcd(0x27,16,2);

// ---------- Bluetooth Setup ----------
const int bluetoothTx = 3;  // leave unconnected (5V unsafe)
const int bluetoothRx = 4;  // connect to JDY-31 TX
SoftwareSerial bleSerial(bluetoothTx, bluetoothRx);
String btBuffer = "";

// ---------- Inputs ----------
const int potPin = A0;
const int buttonPin = 2;

// ---------- Matrix Configuration ----------
struct MatrixMessage {
  const char* text;
  bool flash;
  int duration;
};

struct MatrixOption {
  const char* shortName;
  MatrixMessage messages[2];
};

// Example messages
MatrixOption options[] = {
  { "INCNT", { {"INCIDENT", true, 2000}, {"", false, 0} } },
  { "STY BCK", { {"STAY BACK", false, 2000}, {"", false, 0} } },
  { "WI LOAD", { {"WIDE LOAD", true, 2000}, {"", false, 0} } },
  { "LO LOAD", { {"LONG LOAD", true, 2000}, {"", false, 0} } },
  { "SLW DWN", { {"SLOW", false, 2000}, {"DOWN", false, 2000} } },
  { "PLL OVR", { {"PULL", false, 2000}, {"OVER", false, 2000} } },
  { "LFT ARW", { {"<<<<<<<<<", false, 2000}, {"", false, 0} } },
  { "RGT ARW", { {">>>>>>>>>", false, 2000}, {"", false, 0} } },
  { "FLW ME", { {"FOLLOW ME", true, 2000}, {"", false, 0} } },
  { "NO PASS", { {"DON'T", false, 2000}, {"PASS", false, 2000} } },
  { "THK YOU", { {"THANK YOU", true, 2000}, {"", false, 0} } },
  { "ROAD CLS", { {"ROAD CLOSED", false, 2000}, {"XXXXXXXXXXXX", true, 2000} } }
};

const int numOptions = sizeof(options)/sizeof(options[0]);

// ---------- Variables ----------
int menuIndex = 0;
int confirmedIndex = 0;
const int visibleCount = 3;
bool buttonPressed = false;

// LCD loop
unsigned long lastSwitch = 0;
int currentMsgIndex = 0;
bool flashState = true;
unsigned long lastFlash = 0;

// Custom message
bool customActive = false;
char customText[17];
bool customFlash = false;
unsigned long customDuration = 2000;

// ---------- Setup ----------
void setup() {
  pinMode(potPin, INPUT);
  pinMode(buttonPin, INPUT_PULLUP);

  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setTextColor(WHITE);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  bleSerial.begin(9600);   // JDY-31 default baud

  displayOLED();
}

// ---------- Main Loop ----------
void loop() {
  // 1️⃣ Handle Bluetooth commands
  handleBluetooth();

  // 2️⃣ Potentiometer scroll menu (only if no custom active)
  if(!customActive){
    int potVal = analogRead(potPin);
    int newIndex = map(potVal, 0, 1023, 0, numOptions-1);
    if(newIndex != menuIndex){
      menuIndex = newIndex;
      displayOLED();
    }
  }

  // 3️⃣ Confirm button
  if(digitalRead(buttonPin) == LOW && !buttonPressed){
    buttonPressed = true;
    confirmedIndex = menuIndex;
    customActive = false;
    resetLCDLoop();
  } else if(digitalRead(buttonPin) == HIGH){
    buttonPressed = false;
  }

  // 4️⃣ LCD message loop
  unsigned long now = millis();
  if(customActive){
    if(customFlash && now - lastFlash >= 250){
      flashState = !flashState;
      lastFlash = now;
    }
    lcd.setCursor(0,1);
    lcd.print(customFlash ? (flashState ? customText : "                ") : customText);
  } else {
    MatrixOption opt = options[confirmedIndex];
    MatrixMessage msg = opt.messages[currentMsgIndex];

    if(msg.flash && now - lastFlash >= 250){
      flashState = !flashState;
      lastFlash = now;
    }

    lcd.setCursor((16 - strlen(msg.text))/2, 1);
    lcd.print(msg.flash ? (flashState ? msg.text : "                ") : msg.text);

    if(now - lastSwitch >= msg.duration){
      currentMsgIndex = (currentMsgIndex + 1) % 2;
      lastSwitch = now;
      flashState = true;
      lastFlash = now;
      lcd.clear();
    }
  }

  delay(20);
}

// ---------- Functions ----------

// Handle incoming Bluetooth commands
void handleBluetooth() {
  while (bleSerial.available()) {
    char c = bleSerial.read();
    if (c == '\n' || c == '\r') { // end of command
      btBuffer.trim();
      if(btBuffer.length() > 0){
        processCommand(btBuffer);
      }
      btBuffer = "";
    } else {
      btBuffer += c;
    }
  }
}

// Parse and execute Bluetooth command
void processCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();

  if(cmd.startsWith("SELECT ")){
    int idx = cmd.substring(7).toInt();
    if(idx >= 0 && idx < numOptions){
      menuIndex = idx;
      displayOLED();
    }
  }
  else if(cmd.startsWith("CONFIRM ")){
    int idx = cmd.substring(8).toInt();
    if(idx >= 0 && idx < numOptions){
      confirmedIndex = idx;
      customActive = false;
      resetLCDLoop();
    }
  }
  else if(cmd.startsWith("CUSTOM ")){
    customActive = true;
    customFlash = false;
    String text = cmd.substring(7);
    if(text.startsWith("FLASH ")){
      customFlash = true;
      text = text.substring(6);
    }
    text.toCharArray(customText, 17);
    customDuration = 2000;
    lcd.clear();
  }
}

// Reset LCD loop for new confirmed option
void resetLCDLoop(){
  currentMsgIndex = 0;
  lastSwitch = millis();
  flashState = true;
  lastFlash = millis();
  lcd.clear();
}

// Display OLED menu
void displayOLED(){
  oled.clearDisplay();
  int start = max(0, menuIndex - visibleCount/2);
  int end = min(numOptions-1, start + visibleCount -1);

  int y = 0;
  for(int i=start; i<=end; i++){
    oled.setCursor(0, y);
    oled.print(i == menuIndex ? "> " : "  ");
    oled.print(options[i].shortName);
    y += 16;
  }
  oled.display();
}
