#include <Servo.h>

Servo tiltServo;   // Pin 6 = up/down
Servo panServo;    // Pin 4 = left/right

const int TILT_PIN = 6;
const int PAN_PIN  = 4;

// Adjust these after testing your real mechanical limits
const int PAN_MIN = 25;
const int PAN_MAX = 155;

const int TILT_MIN = 30;
const int TILT_MAX = 150;

int panPos = 90;
int tiltPos = 90;

void setup() {
  Serial.begin(9600);

  panServo.attach(PAN_PIN);
  tiltServo.attach(TILT_PIN);

  panServo.write(panPos);
  tiltServo.write(tiltPos);

  delay(500);
}

void loop() {
  if (Serial.available() > 0) {

    String data = Serial.readStringUntil('\n');

    int commaIndex = data.indexOf(',');

    if (commaIndex > 0) {

      int newPan = data.substring(0, commaIndex).toInt();
      int newTilt = data.substring(commaIndex + 1).toInt();

      newPan = constrain(newPan, PAN_MIN, PAN_MAX);
      newTilt = constrain(newTilt, TILT_MIN, TILT_MAX);

      panPos = newPan;
      tiltPos = newTilt;

      panServo.write(panPos);
      tiltServo.write(tiltPos);
    }
  }
}