#include <Servo.h>

// --------------------
// Servo objects
// --------------------
Servo baseServo;
Servo shoulderServo;
Servo wristServo;
Servo forearmServo;
Servo gripperServo;

// --------------------
// Pins
// --------------------
const int BASE_PIN = 9;
const int SHOULDER_PIN = 7;
const int WRIST_PIN = 11;
const int FOREARM_PIN = 3;
const int GRIPPER_PIN = 5;

// --------------------
// Safety ranges
// --------------------
const int BASE_MIN_US = 500;
const int BASE_MAX_US = 2500;

const int SHOULDER_MIN_US = 860;
const int SHOULDER_MAX_US = 2100;

const int WRIST_MIN_US = 500;
const int WRIST_MAX_US = 2020;

const int FOREARM_MIN_US = 500;
const int FOREARM_MAX_US = 2020;

// Conservative starting range for a small gripper servo.
// Adjust only after testing the physical limits carefully.
const int GRIPPER_MIN_US = 700;
const int GRIPPER_MAX_US = 2300;

// --------------------
// Jog amounts
// --------------------
const int JOG_US = 50;
const int GRIPPER_JOG_US = 25;

// --------------------
// Wrist stabilization during manual shoulder control
// --------------------
const float WRIST_COMP_RATIO = 1.25;

// --------------------
// Attach range
// --------------------
const int ATTACH_MIN_US = 500;
const int ATTACH_MAX_US = 2500;

// --------------------
// Software starting positions
// These values are NOT sent on startup.
// --------------------
int baseUs = 1625;
int shoulderUs = 1560;
int wristUs = 1085;
int forearmUs = 1085;
int gripperUs = 1950;

// --------------------
// Attach states
// --------------------
bool baseAttached = false;
bool shoulderAttached = false;
bool wristAttached = false;
bool forearmAttached = false;
bool gripperAttached = false;

// --------------------
// Pick-and-place routine positions
// --------------------
const int NEUTRAL_BASE = 1625;
const int NEUTRAL_SHOULDER = 1560;
const int NEUTRAL_WRIST = 1085;
const int NEUTRAL_FOREARM = 1085;
const int NEUTRAL_GRIPPER = 1950;

const int ABOVE_BASE = 1575;
const int ABOVE_SHOULDER = 2010;
const int ABOVE_WRIST = 677;
const int ABOVE_FOREARM = 677;
const int ABOVE_GRIPPER = 1950;

const int APPROACH_BASE = 1575;
const int APPROACH_SHOULDER = 2100;
const int APPROACH_WRIST = 741;
const int APPROACH_FOREARM = 741;
const int APPROACH_GRIPPER = 1950;

const int CLOSED_GRIPPER = 1525;

const int CARRY_BASE = 1575;
const int CARRY_SHOULDER = 1550;
const int CARRY_WRIST = 500;
const int CARRY_FOREARM = 500;
const int CARRY_GRIPPER = 1625;

const int DROP_BASE = 2500;
const int DROP_SHOULDER = 2100;
const int DROP_WRIST = 934;
const int DROP_FOREARM = 934;
const int DROP_GRIPPER = 1525;

const int OPEN_GRIPPER = 2025;

// --------------------
// Movement timing
// --------------------
const int FRAME_DELAY_MS = 20;
const int MOVE_TO_NEUTRAL_MS = 1800;
const int MOVE_ABOVE_MS = 2600;
const int FINAL_APPROACH_MS = 2600;
const int CLOSE_GRIPPER_MS = 2200;
const int GRIP_HOLD_MS = 700;
const int LIFT_CARRY_MS = 3000;
const int MOVE_TO_DROP_MS = 3200;
const int OPEN_GRIPPER_MS = 1800;
const int RELEASE_HOLD_MS = 700;
const int RETURN_NEUTRAL_MS = 3200;

void printBanner() {
  Serial.println();
  Serial.println(" __  __ _  __      _   _ ____  ");
  Serial.println("|  \\/  | |/ /     | | | / ___| ");
  Serial.println("| |\\/| | ' / _____| | | \\___ \\ ");
  Serial.println("| |  | | . \\|_____| |_| |___) |");
  Serial.println("|_|  |_|_|\\_\\      \\___/|____/ ");
  Serial.println();
  Serial.println("  Welcome to the MK-US control interface V0.3");
  Serial.println();
}

void printCommands() {
  Serial.println("COMMAND LIST:");
  Serial.println("  A = Base left");
  Serial.println("  D = Base right");
  Serial.println("  W = Shoulder up + wrist compensation down");
  Serial.println("  S = Shoulder down + wrist compensation up");
  Serial.println("  Q = Manual wrist up");
  Serial.println("  E = Manual wrist down");
  Serial.println("  F = Manual forearm up");
  Serial.println("  G = Manual forearm down");
  Serial.println("  Y = Close gripper slightly");
  Serial.println("  U = Open gripper slightly");
  Serial.println("  T = Run automatic pick-and-place routine");
  Serial.println("  R = Report positions");
  Serial.println("  X = Detach all servos");
  Serial.println("  H = Help");
  Serial.println();
}

void printStatus() {
  Serial.print("STATUS | Base: ");
  Serial.print(baseUs);
  Serial.print(" us ");
  Serial.print(baseAttached ? "[attached]" : "[detached]");

  Serial.print(" | Shoulder: ");
  Serial.print(shoulderUs);
  Serial.print(" us ");
  Serial.print(shoulderAttached ? "[attached]" : "[detached]");

  Serial.print(" | Wrist: ");
  Serial.print(wristUs);
  Serial.print(" us ");
  Serial.print(wristAttached ? "[attached]" : "[detached]");

  Serial.print(" | Forearm: ");
  Serial.print(forearmUs);
  Serial.print(" us ");
  Serial.print(forearmAttached ? "[attached]" : "[detached]");

  Serial.print(" | Gripper: ");
  Serial.print(gripperUs);
  Serial.print(" us ");
  Serial.println(gripperAttached ? "[attached]" : "[detached]");
}

void printMove(const char* joint, const char* direction, int positionUs) {
  Serial.print("MOVE | Joint: ");
  Serial.print(joint);
  Serial.print(" | Direction: ");
  Serial.print(direction);
  Serial.print(" | Position: ");
  Serial.print(positionUs);
  Serial.println(" us");
}

void printLimit(const char* joint, const char* direction, int positionUs) {
  Serial.print("LIMIT | Joint: ");
  Serial.print(joint);
  Serial.print(" | Direction: ");
  Serial.print(direction);
  Serial.print(" | Position: ");
  Serial.print(positionUs);
  Serial.println(" us");
}

void attachBaseIfNeeded() {
  if (!baseAttached) {
    baseServo.attach(BASE_PIN, ATTACH_MIN_US, ATTACH_MAX_US);
    baseAttached = true;
    Serial.println("INFO | Base servo attached on pin 9");
  }
}

void attachShoulderIfNeeded() {
  if (!shoulderAttached) {
    shoulderServo.attach(SHOULDER_PIN, ATTACH_MIN_US, ATTACH_MAX_US);
    shoulderAttached = true;
    Serial.println("INFO | Shoulder servo attached on pin 7");
  }
}

void attachWristIfNeeded() {
  if (!wristAttached) {
    wristServo.attach(WRIST_PIN, ATTACH_MIN_US, ATTACH_MAX_US);
    wristAttached = true;
    Serial.println("INFO | Wrist servo attached on pin 11");
  }
}

void attachForearmIfNeeded() {
  if (!forearmAttached) {
    forearmServo.attach(FOREARM_PIN, ATTACH_MIN_US, ATTACH_MAX_US);
    forearmAttached = true;
    Serial.println("INFO | Forearm servo attached on pin 3");
  }
}

void attachGripperIfNeeded() {
  if (!gripperAttached) {
    gripperServo.attach(GRIPPER_PIN, ATTACH_MIN_US, ATTACH_MAX_US);
    gripperAttached = true;
    Serial.println("INFO | Gripper servo attached on pin 5");
  }
}

void attachArmIfNeeded() {
  attachBaseIfNeeded();
  attachShoulderIfNeeded();
  attachWristIfNeeded();
  attachForearmIfNeeded();
}

void writeArmServos() {
  baseServo.writeMicroseconds(baseUs);
  shoulderServo.writeMicroseconds(shoulderUs);
  wristServo.writeMicroseconds(wristUs);
  forearmServo.writeMicroseconds(forearmUs);
}

float smoothStep(float x) {
  return x * x * (3.0 - 2.0 * x);
}

void smoothMoveTo(
  int targetBase,
  int targetShoulder,
  int targetWrist,
  int targetForearm,
  int targetGripper,
  int durationMs,
  const char* label
) {
  attachArmIfNeeded();
  attachGripperIfNeeded();

  targetBase = constrain(targetBase, BASE_MIN_US, BASE_MAX_US);
  targetShoulder = constrain(targetShoulder, SHOULDER_MIN_US, SHOULDER_MAX_US);
  targetWrist = constrain(targetWrist, WRIST_MIN_US, WRIST_MAX_US);
  targetForearm = constrain(targetForearm, FOREARM_MIN_US, FOREARM_MAX_US);
  targetGripper = constrain(targetGripper, GRIPPER_MIN_US, GRIPPER_MAX_US);

  int startBase = baseUs;
  int startShoulder = shoulderUs;
  int startWrist = wristUs;
  int startForearm = forearmUs;
  int startGripper = gripperUs;

  int steps = durationMs / FRAME_DELAY_MS;
  if (steps < 1) {
    steps = 1;
  }

  Serial.print("AUTO | Moving to ");
  Serial.println(label);

  for (int i = 0; i <= steps; i++) {
    float t = (float)i / (float)steps;
    float eased = smoothStep(t);

    baseUs = startBase + (targetBase - startBase) * eased;
    shoulderUs = startShoulder + (targetShoulder - startShoulder) * eased;
    wristUs = startWrist + (targetWrist - startWrist) * eased;
    forearmUs = startForearm + (targetForearm - startForearm) * eased;
    gripperUs = startGripper + (targetGripper - startGripper) * eased;

    baseUs = constrain(baseUs, BASE_MIN_US, BASE_MAX_US);
    shoulderUs = constrain(shoulderUs, SHOULDER_MIN_US, SHOULDER_MAX_US);
    wristUs = constrain(wristUs, WRIST_MIN_US, WRIST_MAX_US);
    forearmUs = constrain(forearmUs, FOREARM_MIN_US, FOREARM_MAX_US);
    gripperUs = constrain(gripperUs, GRIPPER_MIN_US, GRIPPER_MAX_US);

    writeArmServos();
    gripperServo.writeMicroseconds(gripperUs);
    delay(FRAME_DELAY_MS);
  }

  baseUs = targetBase;
  shoulderUs = targetShoulder;
  wristUs = targetWrist;
  forearmUs = targetForearm;
  gripperUs = targetGripper;

  writeArmServos();
  gripperServo.writeMicroseconds(gripperUs);

  Serial.print("AUTO | Reached ");
  Serial.println(label);
  printStatus();
}

void smoothGripperTo(
  int targetGripper,
  int durationMs,
  const char* label
) {
  attachGripperIfNeeded();

  targetGripper = constrain(
    targetGripper,
    GRIPPER_MIN_US,
    GRIPPER_MAX_US
  );

  int startGripper = gripperUs;
  int steps = durationMs / FRAME_DELAY_MS;

  if (steps < 1) {
    steps = 1;
  }

  Serial.print("AUTO | ");
  Serial.println(label);

  for (int i = 0; i <= steps; i++) {
    float t = (float)i / (float)steps;
    float eased = smoothStep(t);

    gripperUs = startGripper
      + (targetGripper - startGripper) * eased;

    gripperUs = constrain(
      gripperUs,
      GRIPPER_MIN_US,
      GRIPPER_MAX_US
    );

    gripperServo.writeMicroseconds(gripperUs);
    delay(FRAME_DELAY_MS);
  }

  gripperUs = targetGripper;
  gripperServo.writeMicroseconds(gripperUs);

  Serial.print("AUTO | Completed ");
  Serial.println(label);
  printStatus();
}

void runAutoRoutine() {
  Serial.println();
  Serial.println("AUTO | Pick-and-place routine started");

  attachArmIfNeeded();
  attachGripperIfNeeded();

  smoothMoveTo(
    NEUTRAL_BASE,
    NEUTRAL_SHOULDER,
    NEUTRAL_WRIST,
    NEUTRAL_FOREARM,
    NEUTRAL_GRIPPER,
    MOVE_TO_NEUTRAL_MS,
    "NEUTRAL START"
  );

  smoothMoveTo(
    ABOVE_BASE,
    ABOVE_SHOULDER,
    ABOVE_WRIST,
    ABOVE_FOREARM,
    ABOVE_GRIPPER,
    MOVE_ABOVE_MS,
    "ABOVE OBJECT"
  );

  smoothMoveTo(
    APPROACH_BASE,
    APPROACH_SHOULDER,
    APPROACH_WRIST,
    APPROACH_FOREARM,
    APPROACH_GRIPPER,
    FINAL_APPROACH_MS,
    "FINAL APPROACH"
  );

  smoothGripperTo(
    CLOSED_GRIPPER,
    CLOSE_GRIPPER_MS,
    "Slowly closing gripper"
  );

  Serial.println("AUTO | Holding object");
  delay(GRIP_HOLD_MS);

  smoothMoveTo(
    CARRY_BASE,
    CARRY_SHOULDER,
    CARRY_WRIST,
    CARRY_FOREARM,
    CARRY_GRIPPER,
    LIFT_CARRY_MS,
    "LIFT AND CARRY"
  );

  smoothMoveTo(
    DROP_BASE,
    DROP_SHOULDER,
    DROP_WRIST,
    DROP_FOREARM,
    DROP_GRIPPER,
    MOVE_TO_DROP_MS,
    "DROP POSITION"
  );

  smoothGripperTo(
    OPEN_GRIPPER,
    OPEN_GRIPPER_MS,
    "Slowly opening gripper"
  );

  Serial.println("AUTO | Holding release position");
  delay(RELEASE_HOLD_MS);

  smoothMoveTo(
    NEUTRAL_BASE,
    NEUTRAL_SHOULDER,
    NEUTRAL_WRIST,
    NEUTRAL_FOREARM,
    NEUTRAL_GRIPPER,
    RETURN_NEUTRAL_MS,
    "RETURN TO NEUTRAL"
  );

  Serial.println("AUTO | Routine complete");
  printStatus();
  Serial.println();
}

void moveShoulderWithCompensation(
  int shoulderDelta,
  const char* shoulderDirection,
  const char* wristCompDirection
) {
  attachShoulderIfNeeded();
  attachWristIfNeeded();

  int oldShoulderUs = shoulderUs;
  int oldWristUs = wristUs;

  int requestedShoulderUs = shoulderUs + shoulderDelta;
  int newShoulderUs = constrain(
    requestedShoulderUs,
    SHOULDER_MIN_US,
    SHOULDER_MAX_US
  );

  int actualShoulderDelta = newShoulderUs - oldShoulderUs;

  int wristDelta = -1 * actualShoulderDelta * WRIST_COMP_RATIO;
  int requestedWristUs = wristUs + wristDelta;
  int newWristUs = constrain(
    requestedWristUs,
    WRIST_MIN_US,
    WRIST_MAX_US
  );

  shoulderUs = newShoulderUs;
  wristUs = newWristUs;

  shoulderServo.writeMicroseconds(shoulderUs);
  wristServo.writeMicroseconds(wristUs);

  if (shoulderUs == oldShoulderUs) {
    printLimit("Shoulder", shoulderDirection, shoulderUs);
  }

  if (wristUs == oldWristUs && wristDelta != 0) {
    printLimit("Wrist", wristCompDirection, wristUs);
  }

  printMove("Shoulder", shoulderDirection, shoulderUs);
  printMove("Wrist", wristCompDirection, wristUs);

  Serial.print("IK-COMP | Shoulder delta: ");
  Serial.print(actualShoulderDelta);
  Serial.print(" us | Wrist delta: ");
  Serial.print(wristUs - oldWristUs);
  Serial.println(" us");
}

void moveGripper(int deltaUs, const char* direction) {
  attachGripperIfNeeded();

  int oldValue = gripperUs;
  gripperUs += deltaUs;
  gripperUs = constrain(
    gripperUs,
    GRIPPER_MIN_US,
    GRIPPER_MAX_US
  );

  gripperServo.writeMicroseconds(gripperUs);

  if (gripperUs == oldValue) {
    printLimit("Gripper", direction, gripperUs);
  }

  printMove("Gripper", direction, gripperUs);
}

void detachAllServos() {
  if (baseAttached) {
    baseServo.detach();
    baseAttached = false;
  }

  if (shoulderAttached) {
    shoulderServo.detach();
    shoulderAttached = false;
  }

  if (wristAttached) {
    wristServo.detach();
    wristAttached = false;
  }

  if (forearmAttached) {
    forearmServo.detach();
    forearmAttached = false;
  }

  if (gripperAttached) {
    gripperServo.detach();
    gripperAttached = false;
  }

  Serial.println("STOP | All servos detached.");
  printStatus();
}

void setup() {
  Serial.begin(115200);

  // Servos are not attached on startup.
  // This prevents automatic startup movement.
  printBanner();
  printCommands();

  Serial.println("READY | Five-servo arm controller active.");
  Serial.println("READY | No servo pulses sent yet.");
  printStatus();
  Serial.println();
}

void loop() {
  if (Serial.available() <= 0) {
    return;
  }

  char key = Serial.read();

  if (key >= 'A' && key <= 'Z') {
    key = key + 32;
  }

  Serial.print("KEY RECEIVED | ");
  Serial.println(key);

  if (key == 'a') {
    attachBaseIfNeeded();

    int oldValue = baseUs;
    baseUs -= JOG_US;
    baseUs = constrain(baseUs, BASE_MIN_US, BASE_MAX_US);
    baseServo.writeMicroseconds(baseUs);

    if (baseUs == oldValue) {
      printLimit("Base", "Left", baseUs);
    }

    printMove("Base", "Left", baseUs);
  }

  else if (key == 'd') {
    attachBaseIfNeeded();

    int oldValue = baseUs;
    baseUs += JOG_US;
    baseUs = constrain(baseUs, BASE_MIN_US, BASE_MAX_US);
    baseServo.writeMicroseconds(baseUs);

    if (baseUs == oldValue) {
      printLimit("Base", "Right", baseUs);
    }

    printMove("Base", "Right", baseUs);
  }

  else if (key == 'w') {
    moveShoulderWithCompensation(
      JOG_US,
      "Up",
      "Down compensation"
    );
  }

  else if (key == 's') {
    moveShoulderWithCompensation(
      -JOG_US,
      "Down",
      "Up compensation"
    );
  }

  else if (key == 'q') {
    attachWristIfNeeded();

    int oldValue = wristUs;
    wristUs += JOG_US;
    wristUs = constrain(
      wristUs,
      WRIST_MIN_US,
      WRIST_MAX_US
    );

    wristServo.writeMicroseconds(wristUs);

    if (wristUs == oldValue) {
      printLimit("Wrist", "Up", wristUs);
    }

    printMove("Wrist", "Up", wristUs);
  }

  else if (key == 'e') {
    attachWristIfNeeded();

    int oldValue = wristUs;
    wristUs -= JOG_US;
    wristUs = constrain(
      wristUs,
      WRIST_MIN_US,
      WRIST_MAX_US
    );

    wristServo.writeMicroseconds(wristUs);

    if (wristUs == oldValue) {
      printLimit("Wrist", "Down", wristUs);
    }

    printMove("Wrist", "Down", wristUs);
  }

  else if (key == 'f') {
    attachForearmIfNeeded();

    int oldValue = forearmUs;
    forearmUs += JOG_US;
    forearmUs = constrain(
      forearmUs,
      FOREARM_MIN_US,
      FOREARM_MAX_US
    );

    forearmServo.writeMicroseconds(forearmUs);

    if (forearmUs == oldValue) {
      printLimit("Forearm", "Up", forearmUs);
    }

    printMove("Forearm", "Up", forearmUs);
  }

  else if (key == 'g') {
    attachForearmIfNeeded();

    int oldValue = forearmUs;
    forearmUs -= JOG_US;
    forearmUs = constrain(
      forearmUs,
      FOREARM_MIN_US,
      FOREARM_MAX_US
    );

    forearmServo.writeMicroseconds(forearmUs);

    if (forearmUs == oldValue) {
      printLimit("Forearm", "Down", forearmUs);
    }

    printMove("Forearm", "Down", forearmUs);
  }

  else if (key == 'y') {
    // Increasing pulse width is assumed to close the gripper.
    moveGripper(GRIPPER_JOG_US, "Close");
  }

  else if (key == 'u') {
    // Decreasing pulse width is assumed to open the gripper.
    moveGripper(-GRIPPER_JOG_US, "Open");
  }

  else if (key == 't') {
    runAutoRoutine();
  }

  else if (key == 'r') {
    printStatus();
  }

  else if (key == 'x') {
    detachAllServos();
  }

  else if (key == 'h') {
    printCommands();
  }

  else {
    Serial.println("UNKNOWN COMMAND");
  }
}
