#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>

// ---------------- RFID ----------------
#define SS_PIN 10
#define RST_PIN 9
MFRC522 rfid(SS_PIN, RST_PIN);

// ---------------- IR ----------------
#define IR_PIN 7

// ---------------- SERVO ----------------
#define SERVO_PIN 6
Servo myServo;

// ---------------- VARIABLES ----------------
bool accessGranted = false;
unsigned long accessTime = 0;
bool alertSent = false;

// ✅ YOUR VALID UID
byte validUID[4] = {0xCC, 0xDE, 0xD0, 0x06};

// ✅ YOUR NUMBER
String ownerNumber = "+919011840547";

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(9600);

  pinMode(IR_PIN, INPUT);

  myServo.attach(SERVO_PIN);
  myServo.write(0);

  SPI.begin();
  rfid.PCD_Init();

  Serial.println("===== FINAL SYSTEM READY =====");
  delay(5000);
}

// ---------------- LOOP ----------------
void loop() {

  // ---------- RFID ----------
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {

    Serial.println("\n--- CARD DETECTED ---");

    Serial.print("UID Size: ");
    Serial.println(rfid.uid.size);

    Serial.print("UID: ");
    for (byte i = 0; i < rfid.uid.size; i++) {
      Serial.print("0x");
      Serial.print(rfid.uid.uidByte[i], HEX);
      Serial.print(" ");
    }
    Serial.println();

    bool isValid = true;

    // ✅ FIXED VALIDATION
    if (rfid.uid.size != 4) {
      isValid = false;
    } else {
      for (byte i = 0; i < 4; i++) {
        if (rfid.uid.uidByte[i] != validUID[i]) {
          isValid = false;
          break;
        }
      }
    }

    if (isValid) {
      Serial.println("✅ ACCESS GRANTED");

      accessGranted = true;
      accessTime = millis();
      alertSent = false;

      openDoor();
      sendSMS("Owner opened petrol tank");

    } else {
      Serial.println("❌ UNKNOWN RFID DETECTED");

      sendSMS("Alert! Unknown RFID card detected");
      delay(3000);
    }

    // 🔥 IMPORTANT FIX (DO NOT REMOVE)
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();

    delay(1000); // allow re-scan
  }

  // ---------- IR ----------
  int irState = digitalRead(IR_PIN);

  if (irState == LOW && !accessGranted && !alertSent) {
    Serial.println("🚨 THEFT DETECTED!");

    sendSMS("ALERT! Petrol theft detected!");
    makeMissCall();

    alertSent = true;
  }

  if (irState == HIGH && alertSent) {
    alertSent = false;
  }

  // ---------- AUTO CLOSE ----------
  if (accessGranted && millis() - accessTime > 10000) {
    accessGranted = false;
    closeDoor();
    sendSMS("Tank locked 🔒");
  }
}

// ---------------- FUNCTIONS ----------------

void openDoor() {
  Serial.println("🔓 Door Opening...");
  myServo.write(90);
}

void closeDoor() {
  Serial.println("🔒 Door Closing...");
  myServo.write(0);
}

// ---------------- SMS ----------------
void sendSMS(String message) {

  Serial.println("Sending SMS...");

  Serial.println("AT");
  delay(1000);

  Serial.println("AT+CMGF=1");
  delay(1000);

  Serial.print("AT+CMGS=\"");
  Serial.print(ownerNumber);
  Serial.println("\"");
  delay(1000);

  Serial.print(message);
  delay(500);

  Serial.write(26);
  delay(5000);

  Serial.println("✅ SMS Sent");
}

// ---------------- CALL ----------------
void makeMissCall() {

  Serial.println("📞 Calling...");

  Serial.print("ATD");
  Serial.print(ownerNumber);
  Serial.println(";");

  delay(20000); // ~4 rings

  Serial.println("ATH");

  Serial.println("Call Ended");
}
