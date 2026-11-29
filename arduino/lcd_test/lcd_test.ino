// Step 2: LCD test for Table Pulse
// Library: "LiquidCrystal I2C" by Frank de Brabander (Library Manager)
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Change 0x27 to the address the scanner showed (often 0x27 or 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long lastUpdate = 0;
unsigned long seconds = 0;

void setup() {
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);       // column 0, row 0
  lcd.print("Table Pulse");
  lcd.setCursor(0, 1);       // column 0, row 1
  lcd.print("Wait: 0s");
}

void loop() {
  // millis() instead of delay(), same style as the state machine later
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    seconds++;

    lcd.setCursor(6, 1);     // right after "Wait: "
    lcd.print(seconds);
    lcd.print("s   ");       // spaces wipe leftover characters
  }
}
