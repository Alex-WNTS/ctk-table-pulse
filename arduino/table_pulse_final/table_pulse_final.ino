// =====================================================================
//  TABLE PULSE - main sketch (Arduino Nano)
//  Guest presses a button -> wait timer runs, LED green/orange/red,
//  buzzer when too late -> server taps RFID badge -> wait time is sent.
//  Uses millis() everywhere, no delay().
//
//  Libraries: "LiquidCrystal I2C" (Frank de Brabander), "MFRC522" (GithubCommunity)
// =====================================================================

#include <SPI.h>
#include <Wire.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>

// ---------- Settings you may need to change ----------
const byte LCD_ADDRESS   = 0x27;  // address from the I2C scanner
const bool COMMON_ANODE  = false; // true if your RGB LED is common anode (long leg to 5V)
const int  OCCUPIED_CM   = 60;    // closer than this = someone at the table

// ---------- Pins ----------
const byte BTN_CALL = 2;    // "Call server"
const byte BTN_BILL = A2;   // "Bill please"
const byte LED_R = 3;
const byte LED_G = 5;
const byte LED_B = 6;
const byte BUZZER = 4;
const byte TRIG = 7;
const byte ECHO = 8;
const byte RFID_RST = 9;
const byte RFID_SS  = 10;
const byte LDR_PIN  = A6;

MFRC522 rfid(RFID_SS, RFID_RST);
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

// ---------- State machine ----------
const byte IDLE    = 0;   // waiting for a guest
const byte CALLED  = 1;   // guest pressed, timer running
const byte ARRIVED = 2;   // server tapped badge, "Thank you" for 3 s
byte state = IDLE;

// Thresholds (seconds), can be changed from Node-RED with THR,<warn>,<max>
unsigned int warnSeconds = 30;
unsigned int maxSeconds  = 60;

bool callIsBill = false;
unsigned long callStart = 0;
unsigned long arrivedAt = 0;
long lastShownSecond = -1;

// Sensors
unsigned long lastData = 0;
int distanceCm = 999;
int ldrRaw = 0;
bool occupied = false;

// Buzzer
unsigned long lastBeepChange = 0;
bool beepOn = false;

// Buttons (debounce)
bool btnLastState[2] = {HIGH, HIGH};
unsigned long btnLastChange[2] = {0, 0};

// LCD message when idle, can be changed from Node-RED with MSG,<text>
char idleMsg[17] = "Press to call";

// Incoming serial commands
char rxBuf[32];
byte rxLen = 0;

// =====================================================================
void setup() {
  Serial.begin(9600);

  pinMode(BTN_CALL, INPUT_PULLUP);
  pinMode(BTN_BILL, INPUT_PULLUP);
  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  SPI.begin();
  rfid.PCD_Init();

  lcd.init();
  lcd.backlight();

  goIdle();
}

// =====================================================================
void loop() {
  unsigned long now = millis();

  readSerial();

  // --- Sensor data every 500 ms ---
  if (now - lastData >= 500) {
    lastData = now;
    distanceCm = readDistance();
    ldrRaw = analogRead(LDR_PIN);
    occupied = distanceCm < OCCUPIED_CM;

    Serial.print(F("DATA,"));
    Serial.print(distanceCm);
    Serial.print(',');
    Serial.print(ldrRaw);
    Serial.print(',');
    Serial.print(occupied ? 1 : 0);
    Serial.print('\n');
  }

  bool callPressed = wasPressed(0, BTN_CALL);
  bool billPressed = wasPressed(1, BTN_BILL);

  // --- State machine ---
  if (state == IDLE) {
    setColor(0, 0, 0);
    buzzerOff();
    if (callPressed) startCall(false);
    else if (billPressed) startCall(true);
  }

  else if (state == CALLED) {
    unsigned long waitS = (now - callStart) / 1000;

    if (waitS < warnSeconds)      setColor(0, 255, 0);    // green
    else if (waitS < maxSeconds)  setColor(255, 80, 0);   // orange
    else                          setColor(255, 0, 0);    // red

    if (waitS >= maxSeconds) beepPattern(now);
    else buzzerOff();

    if ((long)waitS != lastShownSecond) {
      lastShownSecond = waitS;
      lcd.setCursor(0, 1);
      lcd.print(F("Wait: "));
      lcd.print(waitS);
      lcd.print(F("s   "));
    }

    char uid[21];
    if (readCard(uid)) {
      serverArrived(uid, waitS);
    }
  }

  else if (state == ARRIVED) {
    setColor(0, 0, 255);   // blue = served
    buzzerOff();
    if (now - arrivedAt >= 3000) goIdle();
  }
}

// =====================================================================
//  State changes
// =====================================================================
void goIdle() {
  state = IDLE;
  setColor(0, 0, 0);
  buzzerOff();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Table Pulse"));
  lcd.setCursor(0, 1);
  lcd.print(idleMsg);
}

void startCall(bool bill) {
  state = CALLED;
  callIsBill = bill;
  callStart = millis();
  lastShownSecond = -1;

  lcd.clear();
  lcd.setCursor(0, 0);
  if (bill) lcd.print(F("Bill coming!"));
  else      lcd.print(F("Server coming!"));

  Serial.print(F("EVT,CALL,"));
  Serial.print(bill ? F("BILL") : F("SERVICE"));
  Serial.print('\n');
}

void serverArrived(const char *uid, unsigned long waitS) {
  state = ARRIVED;
  arrivedAt = millis();
  buzzerOff();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Thank you!"));
  lcd.setCursor(0, 1);
  lcd.print(F("Wait was "));
  lcd.print(waitS);
  lcd.print('s');

  Serial.print(F("EVT,ARRIVE,"));
  Serial.print(uid);
  Serial.print(',');
  Serial.print(waitS);
  Serial.print('\n');
}

// =====================================================================
//  Inputs
// =====================================================================
// Returns true once when the button goes from released to pressed.
bool wasPressed(byte i, byte pin) {
  bool reading = digitalRead(pin);
  bool pressed = false;
  if (reading != btnLastState[i] && millis() - btnLastChange[i] > 50) {
    btnLastChange[i] = millis();
    btnLastState[i] = reading;
    if (reading == LOW) pressed = true;   // INPUT_PULLUP: LOW = pressed
  }
  return pressed;
}

int readDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long duration = pulseIn(ECHO, HIGH, 25000UL); // max ~4 m
  if (duration == 0) return 999;                         // no echo
  long cm = duration / 58;
  if (cm > 999) cm = 999;
  return (int)cm;
}

// Reads a card. Returns true and fills uid (e.g. "A1B2C3D4") if a card was tapped.
bool readCard(char *uid) {
  if (!rfid.PICC_IsNewCardPresent()) return false;
  if (!rfid.PICC_ReadCardSerial()) return false;

  const char hex[] = "0123456789ABCDEF";
  byte pos = 0;
  for (byte i = 0; i < rfid.uid.size && i < 10; i++) {
    uid[pos++] = hex[rfid.uid.uidByte[i] >> 4];
    uid[pos++] = hex[rfid.uid.uidByte[i] & 0x0F];
  }
  uid[pos] = '\0';

  rfid.PICC_HaltA();
  return true;
}

// =====================================================================
//  Outputs
// =====================================================================
// LED brightness follows the room light (LDR).
// If the LED gets BRIGHTER in the dark, swap 40 and 255 below.
void setColor(int r, int g, int b) {
  int brightness = map(ldrRaw, 0, 1023, 40, 255);
  r = (long)r * brightness / 255;
  g = (long)g * brightness / 255;
  b = (long)b * brightness / 255;

  if (COMMON_ANODE) { r = 255 - r; g = 255 - g; b = 255 - b; }

  analogWrite(LED_R, r);
  analogWrite(LED_G, g);
  analogWrite(LED_B, b);
}

void beepPattern(unsigned long now) {
  if (beepOn && now - lastBeepChange >= 200) {
    digitalWrite(BUZZER, LOW);
    beepOn = false;
    lastBeepChange = now;
  } else if (!beepOn && now - lastBeepChange >= 800) {
    digitalWrite(BUZZER, HIGH);
    beepOn = true;
    lastBeepChange = now;
  }
}

void buzzerOff() {
  digitalWrite(BUZZER, LOW);
  beepOn = false;
}

// =====================================================================
//  Commands from Node-RED: THR,<warn>,<max>  |  MSG,<text>  |  RST
// =====================================================================
void readSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (rxLen > 0) {
        rxBuf[rxLen] = '\0';
        handleCommand(rxBuf);
        rxLen = 0;
      }
    } else if (rxLen < sizeof(rxBuf) - 1) {
      rxBuf[rxLen++] = c;
    }
  }
}

void handleCommand(char *cmd) {
  if (strncmp(cmd, "THR,", 4) == 0) {
    int w, m;
    if (sscanf(cmd + 4, "%d,%d", &w, &m) == 2 && w > 0 && m > w) {
      warnSeconds = w;
      maxSeconds = m;
    }
  }
  else if (strncmp(cmd, "MSG,", 4) == 0) {
    strncpy(idleMsg, cmd + 4, 16);
    idleMsg[16] = '\0';
    if (state == IDLE) goIdle();   // show it right away
  }
  else if (strcmp(cmd, "RST") == 0) {
    goIdle();
  }
}
