// Ultrasonic test for Table Pulse (HC-SR04)
// TRIG on D7, ECHO on D8. Prints the distance every 500 ms.
// Open Serial Monitor at 9600 baud.

const int TRIG = 7;
const int ECHO = 8;
const int OCCUPIED_CM = 60;   // closer than this = someone at the table

unsigned long lastRead = 0;

void setup() {
  Serial.begin(9600);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
}

void loop() {
  if (millis() - lastRead >= 500) {
    lastRead = millis();

    // Send a 10 microsecond pulse: the sensor sends out a sound wave
    digitalWrite(TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG, LOW);

    // Measure how long the echo takes to come back (max 25 ms = ~4 m)
    unsigned long duration = pulseIn(ECHO, HIGH, 25000UL);

    if (duration == 0) {
      Serial.println("No echo (nothing in range)");
      return;
    }

    // Sound: ~0.034 cm per microsecond, there and back -> divide by 58
    int distance = duration / 58;

    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.print(" cm  ->  ");
    Serial.println(distance < OCCUPIED_CM ? "OCCUPIED" : "free");
  }
}
