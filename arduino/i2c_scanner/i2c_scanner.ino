// Step 1: find the I2C address of the LCD backpack
// Open Serial Monitor at 9600 baud after uploading.
#include <Wire.h>

void setup() {
  Wire.begin();
  Serial.begin(9600);
  while (!Serial) {}
  Serial.println("Scanning I2C bus...");

  byte found = 0;
  for (byte address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.print("Device found at 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
      found++;
    }
  }
  if (found == 0) Serial.println("Nothing found - check wiring (SDA=A4, SCL=A5).");
  else Serial.println("Done.");
}

void loop() {}
