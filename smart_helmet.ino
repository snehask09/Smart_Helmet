#include <SoftwareSerial.h>

// ---------------- PIN CONFIG ----------------
const int alcoholPin   = A0;
const int pulsePin     = A1;
const int eyePin       = 8;     // IR sensor (LOW = Eye Closed)
const int vibrationPin = 7;     // SW-420 (HIGH = Vibration)
const int helmetPin    = 6;     // Limit switch (LOW = Helmet Worn)
const int relayPin     = 5;     // Engine lock relay
const int buzzerPin    = 4;     // Buzzer

// GPS
SoftwareSerial gpsSerial(10, 11);   // RX, TX

// ---------------- VARIABLES ----------------
bool vehicleStartedMessage = false;
bool accidentMessageSent = false;

String gpsData = "";
String latitude = "";
String longitude = "";

void setup() {
  Serial.begin(9600);
  gpsSerial.begin(9600);

  pinMode(eyePin, INPUT);
  pinMode(vibrationPin, INPUT);
  pinMode(helmetPin, INPUT_PULLUP);
  pinMode(relayPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);

  digitalWrite(relayPin, HIGH); // Engine OFF

  Serial.println("SMART HELMET SYSTEM STARTED");
}

// ---------------------------------------------------------------
void loop() {
  int alcoholValue = analogRead(alcoholPin);
  int pulseValue   = analogRead(pulsePin);
  int eyeState     = digitalRead(eyePin);
  int vibrationState = digitalRead(vibrationPin);
  int helmetState = digitalRead(helmetPin);

  // ---------------- PRINT SENSOR VALUES ----------------
  Serial.println("----- SENSOR VALUES -----");
  Serial.print("Alcohol: "); Serial.println(alcoholValue);
  Serial.print("Pulse: "); Serial.println(pulseValue);
  Serial.print("Eye (0=Closed,1=Open): "); Serial.println(eyeState);
  Serial.print("Vibration (0=No,1=Yes): "); Serial.println(vibrationState);
  Serial.print("Helmet (0=Worn,1=Not Worn): "); Serial.println(helmetState);

  // ---------------- HELMET CHECK (ENGINE CONTROL) ----------------
  if (helmetState == LOW) {
    digitalWrite(relayPin, LOW);     // Engine ON

    if (!vehicleStartedMessage) {
      getGPS();

      if (alcoholValue > 350) {
        Serial.println("ALERT: DRIVER IS DRUNK! Vehicle started.");
      } else {
        Serial.println("Driver is SOBER. Vehicle started.");
      }
      Serial.println("GPS: " + latitude + "," + longitude);

      vehicleStartedMessage = true;
    }
  }
  else {
    digitalWrite(relayPin, HIGH);    // Engine OFF
    vehicleStartedMessage = false;
  }

  // ---------------- ALCOHOL SAFETY LOCK ----------------
  if (alcoholValue > 350) {
    digitalWrite(relayPin, HIGH);   // Force OFF
    buzzerAlert();
    Serial.println("DRUNK DRIVING ATTEMPT BLOCKED!");
    delay(2000);
  }

  // ---------------- DROWSINESS (IR SENSOR) ----------------
  if (eyeState == LOW) {      // Eye closed
    buzzerAlert();
    Serial.println("DROWSINESS DETECTED!");
  }

  // ---------------- ACCIDENT DETECTION ----------------
  if (vibrationState == HIGH) {
    if (!accidentMessageSent) {
      getGPS();
      Serial.println("ACCIDENT DETECTED!");
      Serial.println("GPS: " + latitude + "," + longitude);

      accidentMessageSent = true;
    }
  } else {
    accidentMessageSent = false;
  }

  Serial.println("-------------------------\n");
  delay(2000); // Print every 1 second
}

// ============================================================
//                   UTILITY FUNCTIONS
// ============================================================

void buzzerAlert() {
  tone(buzzerPin, 1200);
  delay(300);
  noTone(buzzerPin);
}

// ---------------- GET GPS ----------------
void getGPS() {
  gpsData = "";
  unsigned long start = millis();

  while (millis() - start < 2000) {
    while (gpsSerial.available()) {
      char c = gpsSerial.read();
      gpsData += c;

      if (gpsData.indexOf("$GPRMC") >= 0) {
        parseGPS(gpsData);
        return;
      }
    }
  }
}

void parseGPS(String data) {
  int firstComma = data.indexOf(',') + 1;
  int secondComma = data.indexOf(',', firstComma);
  int thirdComma = data.indexOf(',', secondComma + 1);
  int fourthComma = data.indexOf(',', thirdComma + 1);

  latitude  = data.substring(secondComma + 1, thirdComma);
  longitude = data.substring(thirdComma + 1, fourthComma);

  if (latitude.length() < 3) latitude = "0";
  if (longitude.length() < 3) longitude = "0";
}
