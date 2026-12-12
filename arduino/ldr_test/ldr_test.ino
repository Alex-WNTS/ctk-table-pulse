// LDR test for Table Pulse
// LDR voltage divider on A6 (analog only on the Nano).
// Shows raw value (0-1023) and percentage, and dims the green LED on D5
// to match the room light. Open Serial Monitor at 9600 baud.

const int LDR_PIN = A6;
const int LED_G = 5;          // green leg of the RGB LED (PWM pin)
const bool COMMON_ANODE = false;

unsigned long lastRead = 0;

void setup() {
  Serial.begin(9600);
  pinMode(LED_G, OUTPUT);
}

void loop() {
  if (millis() - lastRead >= 500) {
    lastRead = millis();

    int raw = analogRead(LDR_PIN);              // 0 - 1023
    int percent = map(raw, 0, 1023, 0, 100);    // 0 - 100 %
    int brightness = map(raw, 0, 1023, 40, 255); // never fully off

    analogWrite(LED_G, COMMON_ANODE ? 255 - brightness : brightness);

    Serial.print("Raw: ");
    Serial.print(raw);
    Serial.print("   Light: ");
    Serial.print(percent);
    Serial.print(" %   LED brightness: ");
    Serial.println(brightness);
  }
}
