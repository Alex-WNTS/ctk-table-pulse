// Buzzer test for Table Pulse
// Active buzzer on D4. Beeps 200 ms on / 800 ms off, using millis() (no delay).

const int BUZZER_PIN = 4;

const unsigned long BEEP_ON  = 200;   // ms buzzer on
const unsigned long BEEP_OFF = 800;   // ms buzzer off

bool buzzerOn = false;
unsigned long lastChange = 0;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  unsigned long now = millis();

  if (buzzerOn && now - lastChange >= BEEP_ON) {
    digitalWrite(BUZZER_PIN, LOW);    // turn off
    buzzerOn = false;
    lastChange = now;
  }
  else if (!buzzerOn && now - lastChange >= BEEP_OFF) {
    digitalWrite(BUZZER_PIN, HIGH);   // turn on
    buzzerOn = true;
    lastChange = now;
  }
}
