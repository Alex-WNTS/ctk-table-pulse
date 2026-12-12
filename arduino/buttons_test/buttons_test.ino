// Buttons test for Table Pulse
// Call button on D2, Bill button on A2 (used as a digital pin).
// INPUT_PULLUP: no resistor needed. Not pressed = HIGH, pressed = LOW.
// Open Serial Monitor at 9600 baud.

const int BTN_CALL = 2;
const int BTN_BILL = A2;

bool lastCall = HIGH;
bool lastBill = HIGH;

void setup() {
  Serial.begin(9600);
  pinMode(BTN_CALL, INPUT_PULLUP);
  pinMode(BTN_BILL, INPUT_PULLUP);
  Serial.println("Press a button...");
}

void loop() {
  bool call = digitalRead(BTN_CALL);
  bool bill = digitalRead(BTN_BILL);

  // Only print when the button goes from not pressed to pressed
  if (call == LOW && lastCall == HIGH) Serial.println("CALL button pressed");
  if (bill == LOW && lastBill == HIGH) Serial.println("BILL button pressed");

  lastCall = call;
  lastBill = bill;
}
