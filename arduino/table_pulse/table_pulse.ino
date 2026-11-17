/*
  Table Pulse - step 1: call button + RGB status LED
  ---------------------------------------------------
  Press the button  -> a guest "call" starts.
  The LED shows how long the guest has been waiting:
    green  = fine
    orange = waiting longer than warnSeconds
    red    = waiting longer than maxSeconds
  Press the button again -> the call is answered
  (later this will be done by the server's RFID badge).
*/

// ---------- Pins ----------
const int PIN_BUTTON_CALL = 2;   // push button to GND, uses the internal pull-up
const int PIN_LED_RED     = 3;   // PWM pins (~) so we can mix colours
const int PIN_LED_GREEN   = 5;
const int PIN_LED_BLUE    = 6;

// ---------- Thresholds in seconds ----------
unsigned long warnSeconds = 10;  // after this: orange
unsigned long maxSeconds  = 20;  // after this: red
                                 // both counters start at the same time

// ---------- Call state ----------
bool isCalling = false;          // is a guest waiting right now?
unsigned long callStartMs = 0;   // value of millis() when the call started --> usefull to measure response time. 

// ---------- Button debounce ----------
const unsigned long DEBOUNCE_MS = 50;  // ignore bouncing shorter than 50 ms
int lastReading = HIGH;                // raw reading from the previous loop
int stableState = HIGH;                // debounced (trusted) button state
unsigned long lastChangeMs = 0;        // when the raw reading last changed
                                       // Used to make sure we don't count accidental presses/spamming the button


void setup() {
  Serial.begin(9600);

  pinMode(PIN_BUTTON_CALL, INPUT_PULLUP);  // not pressed = HIGH, pressed = LOW 
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);

  setColor(0, 0, 0);                        // start with the LED off
  Serial.println("Table Pulse ready");
}


void loop() {
  // loop() never waits: it checks the button and updates the LED
  // thousands of times per second.
  if (buttonPressed()) {
    toggleCall();
  }
  updateStatusLed();
}


// Returns true ONCE at the moment the button is pressed (debounced).
bool buttonPressed() {
  int reading = digitalRead(PIN_BUTTON_CALL);

  // The raw reading changed (could be real, could be bouncing): restart the timer.
  if (reading != lastReading) {
    lastChangeMs = millis();
    lastReading = reading;
  }

  // The reading has been the same for longer than DEBOUNCE_MS: we trust it.
  if (millis() - lastChangeMs > DEBOUNCE_MS && reading != stableState) {
    stableState = reading;
    if (stableState == LOW) {   // LOW = pressed (because of INPUT_PULLUP)
      return true;
    }
  }
  return false;
}


// Starts a call, or ends it if one is already running.
void toggleCall() {
  if (!isCalling) {
    isCalling = true;
    callStartMs = millis();
    Serial.println("EVT,CALL,SERVICE");
  } else {
    unsigned long waitSeconds = (millis() - callStartMs) / 1000;
    isCalling = false;
    Serial.print("Answered after ");
    Serial.print(waitSeconds);
    Serial.println(" s");
  }
}


// Chooses the LED colour based on how long the guest has been waiting.
void updateStatusLed() {
  if (!isCalling) {
    setColor(0, 0, 40);          // nobody waiting: soft blue glow
    return;
  }

  unsigned long waitSeconds = (millis() - callStartMs) / 1000;

  if (waitSeconds < warnSeconds) {
    setColor(0, 255, 0);        // green
  } else if (waitSeconds < maxSeconds) {
    setColor(255, 50, 0);       // orange (a lot of red + a bit of green)
  } else {
    setColor(255, 0, 0);        // red
  }
}


// Sets the RGB LED colour. Each value: 0 (off) to 255 (full brightness).
void setColor(int red, int green, int blue) {
  analogWrite(PIN_LED_RED, red);
  analogWrite(PIN_LED_GREEN, green);
  analogWrite(PIN_LED_BLUE, blue);
}
