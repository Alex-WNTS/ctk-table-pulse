// RFID test for Table Pulse
// Library: "MFRC522" by GithubCommunity (Library Manager)
// Open Serial Monitor at 9600 baud, then hold a card or tag on the reader.

#include <SPI.h>
#include <MFRC522.h>

const int SS_PIN  = 10;   // RC522 SDA
const int RST_PIN = 9;    // RC522 RST

MFRC522 rfid(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();

  // Shows the reader's firmware version. "0x0" or "0xFF" means a wiring problem.
  rfid.PCD_DumpVersionToSerial();
  Serial.println("Hold a card or tag on the reader...");
}

void loop() {
  // No new card? Do nothing and keep looping.
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  // Build the UID as one hex string, e.g. "A1B2C3D4"
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();

  Serial.print("Card UID: ");
  Serial.println(uid);

  rfid.PICC_HaltA();   // stop reading this card until it is removed
}
