/*
 * Project: Autonomous 2WD Robot Car with Gas Alarm
 * Course: Microprocessor and Interfacing Lab
 * Board: Arduino UNO R3 / TinkerCAD
 * Team: [Enter student names]
 * Slide switch: battery + -> switch -> L293D pin 8.
 * D12 is unused. Buzzer + is wired to D13 and - to GND.
 * Optional calibration modes stop the motors during sensor tests.
 * Gas sampling and one unified Serial status use separate time intervals.
 */

#include <string.h>  // Compare decision labels without dynamic String objects.

// ========== BLOCK 1: PIN DEFINITIONS AND CONSTANTS ==========

const byte FRONT_TRIG = 2;
const byte FRONT_ECHO = 3;
const byte LEFT_TRIG  = 4;
const byte LEFT_ECHO  = 5;
const byte RIGHT_TRIG = 6;
const byte RIGHT_ECHO = 7;

const byte LEFT_IN1  = 8;   // L293D pin 2
const byte LEFT_IN2  = 9;   // L293D pin 7
const byte RIGHT_IN1 = 10;  // L293D pin 10
const byte RIGHT_IN2 = 11;  // L293D pin 15

const byte BUZZER_PIN = 13;
const byte GAS_PIN = A0;

const int SAFE_DISTANCE = 45;       // cm
const int GAS_THRESHOLD = 675;      // ADC: calibrated in TinkerCAD
const unsigned long GAS_SAMPLE_MS = 20UL;  // Sample A0 at a regular interval
const unsigned long STATUS_REPORT_MS = 3000UL; // One clear status report every 3 s
const bool GAS_SENSOR_TEST_MODE = false;     // Gas/buzzer only
const bool DISTANCE_CALIBRATION_MODE = false; // Read all three distances; motors stopped
const int BUZZER_FREQUENCY = 850;   // Hz

const int FORWARD = 1;
const int REVERSE = -1;
const int STOP = 0;

const int INVALID_DISTANCE = -1;   // Echo timeout
const int NOT_READ = -2;            // Sensor not needed/read yet

const unsigned long ECHO_TIMEOUT = 25000UL;      // microseconds
const unsigned long SENSOR_INTERVAL_MS = 60UL;   // quiet time
const unsigned long TURN_90_MS = 346UL;           // calibrate
const unsigned long TURN_180_MS = 692UL;          // calibrate

enum SensorStage { READ_FRONT, READ_RIGHT, READ_LEFT };
SensorStage nextSensor = READ_FRONT;

int frontDistance = NOT_READ;
int rightDistance = NOT_READ;
int leftDistance = NOT_READ;
unsigned long lastSensorTime = 0;

bool turnActive = false;
unsigned long turnStartTime = 0;
unsigned long turnDuration = 0;

int gasReading = 0;
bool gasAlarmActive = false;

// Store the latest completed scan and the current motor command separately.
int reportedFront = NOT_READ;
int reportedRight = NOT_READ;
int reportedLeft = NOT_READ;
const char* lastDecision = "WAITING FOR SCAN";
const char* movementCommand = "STOPPED";
const char* lastTurnResult = "NONE";
unsigned long completedTurns = 0;
bool statusRequested = true;                // Print important events immediately.
const char* statusEvent = "STARTUP";
unsigned long lastStatusReportMs = 0;

// ========== BLOCK 2: MOTOR CONTROL ==========

/*
 * Description: Configure the four L293D control pins.
 * Inputs: None.
 * Returns: None.
 */
void initializeMotors() {
  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);
  pinMode(RIGHT_IN1, OUTPUT);
  pinMode(RIGHT_IN2, OUTPUT);
}

/*
 * Description: Set the direction of one DC motor.
 * Inputs: in1, in2 - Arduino pins; direction - FORWARD/REVERSE/STOP.
 * Returns: None.
 */
void setMotor(byte in1, byte in2, int direction) {
  digitalWrite(in1, direction == FORWARD ? HIGH : LOW);
  digitalWrite(in2, direction == REVERSE ? HIGH : LOW);
}

/*
 * Description: Control the left and right motors.
 * Inputs: leftDir, rightDir - motor direction commands.
 * Returns: None.
 */
void setMotors(int leftDir, int rightDir) {
  setMotor(LEFT_IN1, LEFT_IN2, leftDir);
  setMotor(RIGHT_IN1, RIGHT_IN2, rightDir);
}

/*
 * Description: Stop both motors and cancel an unfinished turn.
 * Inputs: None.
 * Returns: None.
 */
void stopRobot() {
  setMotors(STOP, STOP);
  movementCommand = "STOPPED";
  if (turnActive) {
    lastTurnResult = "TURN CANCELLED";  // Gas may interrupt a timed turn.
  }
  turnActive = false;
  turnDuration = 0;
}

/*
 * Description: Drive both motors forward.
 * Inputs: None.
 * Returns: None.
 */
void moveForward() {
  turnActive = false;
  setMotors(FORWARD, FORWARD);
  movementCommand = "FORWARD";
}

// ========== BLOCK 3: ULTRASONIC SENSORS ==========

/*
 * Description: Configure the trigger and echo pins of one sensor.
 * Inputs: trigPin - trigger output; echoPin - echo input.
 * Returns: None.
 */
void initializeUltrasonic(byte trigPin, byte echoPin) {
  pinMode(trigPin, OUTPUT);
  digitalWrite(trigPin, LOW);
  pinMode(echoPin, INPUT);
}

/*
 * Description: Initialize all three ultrasonic sensors.
 * Inputs: None.
 * Returns: None.
 */
void initializeSensors() {
  initializeUltrasonic(FRONT_TRIG, FRONT_ECHO);
  initializeUltrasonic(LEFT_TRIG, LEFT_ECHO);
  initializeUltrasonic(RIGHT_TRIG, RIGHT_ECHO);
}

/*
 * Description: Measure one ultrasonic distance in centimeters.
 * Inputs: trigPin, echoPin - sensor pin numbers.
 * Returns: Distance in cm, or INVALID_DISTANCE on timeout.
 */
int readDistance(byte trigPin, byte echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);  // Trigger the ultrasonic pulse.
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT);
  if (duration == 0) {
    return INVALID_DISTANCE;  // No valid echo; do not assume clearance.
  }

  return (int)(duration / 58UL);  // Round-trip echo time to cm.
}

/*
 * Description: Check whether a measured path is clear.
 * Inputs: distance - measured distance in cm.
 * Returns: True if distance is at least 45 cm; otherwise false.
 */
bool isPathClear(int distance) {
  return distance >= SAFE_DISTANCE;
}

// ========== BLOCK 4: NON-BLOCKING TURNS ==========

/*
 * Description: Begin a timed in-place rotation without delay().
 * Inputs: leftDir, rightDir - motor commands; duration - time in ms.
 * Returns: None.
 */
void startTimedTurn(int leftDir, int rightDir, unsigned long duration) {
  setMotors(leftDir, rightDir);
  turnStartTime = millis();
  turnDuration = duration;
  turnActive = true;
}

/*
 * Description: Start an approximately 90-degree right turn.
 * Inputs: None.
 * Returns: None.
 */
void turnRight() {
  startTimedTurn(FORWARD, REVERSE, TURN_90_MS);
  movementCommand = "RIGHT 90";
}

/*
 * Description: Start an approximately 90-degree left turn.
 * Inputs: None.
 * Returns: None.
 */
void turnLeft() {
  startTimedTurn(REVERSE, FORWARD, TURN_90_MS);
  movementCommand = "LEFT 90";
}

/*
 * Description: Start an approximately 180-degree left rotation.
 * Inputs: None.
 * Returns: None.
 */
void rotate180() {
  startTimedTurn(REVERSE, FORWARD, TURN_180_MS);
  movementCommand = "ROTATE 180";
}

/*
 * Description: Check whether a timed rotation is active.
 * Inputs: None.
 * Returns: True if a turn is active.
 */
bool isTurning() {
  return turnActive;
}

/*
 * Description: End a turn when its elapsed time reaches the limit.
 * Inputs: None.
 * Returns: True only when an active turn has just finished.
 */
bool updateTurn() {
  if (isTurning() && millis() - turnStartTime >= turnDuration) {
    stopRobot();
    lastTurnResult = "TURN COMPLETED";
    completedTurns++;  // Retain evidence even between periodic status reports.
    return true;
  }
  return false;
}

// ========== BLOCK 5: OBSTACLE AVOIDANCE ==========

/*
 * Description: Discard old measurements and restart with the front.
 * Inputs: None.
 * Returns: None.
 */
void resetSensorScan() {
  frontDistance = NOT_READ;
  rightDistance = NOT_READ;
  leftDistance = NOT_READ;
  nextSensor = READ_FRONT;
  lastSensorTime = millis();
}

/*
 * Description: Read only the sensor required for the next decision.
 * Inputs: None.
 * Returns: True when enough information is available; otherwise false.
 */
bool readNextSensor() {
  if (millis() - lastSensorTime < SENSOR_INTERVAL_MS) {
    return false;  // Allow echoes from the previous ping to settle.
  }

  bool decisionReady = false;

  switch (nextSensor) {
    case READ_FRONT:
      rightDistance = NOT_READ;
      leftDistance = NOT_READ;
      frontDistance = readDistance(FRONT_TRIG, FRONT_ECHO);

      if (isPathClear(frontDistance)) {
        decisionReady = true;
      } else {
        stopRobot();  // Brake before checking a side.
        if (frontDistance < 0) {
          decisionReady = true;  // Invalid measurement: stay stopped.
        } else {
          nextSensor = READ_RIGHT;
        }
      }
      break;

    case READ_RIGHT:
      rightDistance = readDistance(RIGHT_TRIG, RIGHT_ECHO);

      if (rightDistance < 0 || isPathClear(rightDistance)) {
        decisionReady = true;
      } else {
        nextSensor = READ_LEFT;  // Read left only if right is blocked.
      }
      break;

    case READ_LEFT:
      leftDistance = readDistance(LEFT_TRIG, LEFT_ECHO);
      decisionReady = true;
      break;
  }

  lastSensorTime = millis();

  if (decisionReady) {
    nextSensor = READ_FRONT;
  }
  return decisionReady;
}

/*
 * Description: Print a distance in cm or its measurement status.
 * Inputs: distance - cm, NOT_READ, or INVALID_DISTANCE.
 * Returns: None.
 */
void printDistance(int distance) {
  if (distance == NOT_READ) {
    Serial.println(F("NOT READ"));
  } else if (distance == INVALID_DISTANCE) {
    Serial.println(F("INVALID"));
  } else {
    Serial.print(distance);
    Serial.println(F(" cm"));
  }
}

/*
 * Description: Save the latest completed scan and request a report on a changed decision.
 * Inputs: action - label of the selected decision or calibration mode.
 * Returns: None.
 */
void recordDecision(const char* action) {
  // Preserve coherent measurements even while a new scan is incomplete.
  reportedFront = frontDistance;
  reportedRight = rightDistance;
  reportedLeft = leftDistance;

  if (strcmp(action, lastDecision) != 0) {
    lastDecision = action;
    statusRequested = true;
    statusEvent = "DECISION CHANGED";
  }
}

/*
 * Description: Read all three ultrasonic sensors sequentially for calibration.
 * Inputs: None (uses the normal sensor pins, timing and distance conversion).
 * Returns: None. Stores the three measurements for the unified status report.
 */
void calibrateDistances() {
  if (millis() - lastSensorTime < SENSOR_INTERVAL_MS) {
    return;  // Maintain a quiet interval between pings.
  }

  switch (nextSensor) {
    case READ_FRONT:
      frontDistance = readDistance(FRONT_TRIG, FRONT_ECHO);
      nextSensor = READ_RIGHT;
      break;

    case READ_RIGHT:
      rightDistance = readDistance(RIGHT_TRIG, RIGHT_ECHO);
      nextSensor = READ_LEFT;
      break;

    case READ_LEFT:
      leftDistance = readDistance(LEFT_TRIG, LEFT_ECHO);
      nextSensor = READ_FRONT;
      recordDecision("DISTANCE CALIBRATION");
      break;
  }

  lastSensorTime = millis();
}

/*
 * Description: Apply front/right/left priority using fresh readings.
 * Inputs: None.
 * Returns: None.
 */
void avoidObstacles() {
  if (frontDistance < 0) {
    stopRobot();
    recordDecision("STOP: FRONT ERROR");
  } else if (isPathClear(frontDistance)) {
    moveForward();
    recordDecision("FORWARD");
  } else if (rightDistance < 0) {
    stopRobot();
    recordDecision("STOP: RIGHT ERROR");
  } else if (isPathClear(rightDistance)) {
    turnRight();
    recordDecision("RIGHT 90");
  } else if (leftDistance < 0) {
    stopRobot();
    recordDecision("STOP: LEFT ERROR");
  } else if (isPathClear(leftDistance)) {
    turnLeft();
    recordDecision("LEFT 90");
  } else {
    rotate180();  // All three measured paths are blocked.
    recordDecision("ROTATE 180");
  }
}

// ========== BLOCK 6: GAS ALARM ==========

/*
 * Description: Configure the gas input and piezo buzzer.
 * Inputs: None.
 * Returns: None.
 */
void initializeGasAlarm() {
  pinMode(GAS_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW);  // Explicit idle output.
}

/*
 * Description: Sample A0 at regular intervals and prioritize the gas alarm.
 * Inputs: forceSample - true to read immediately before a new motion decision.
 * Returns: True while motion must be inhibited, including recovery.
 */
bool handleGasAlarm(bool forceSample) {
  static bool hasSample = false;
  static unsigned long lastGasSample = 0;
  unsigned long now = millis();

  if (!forceSample && hasSample && now - lastGasSample < GAS_SAMPLE_MS) {
    return gasAlarmActive;  // Preserve the alarm state between readings.
  }

  hasSample = true;
  lastGasSample = now;
  gasReading = analogRead(GAS_PIN); // Raw ADC; no filtering or artificial offset.

  if (gasReading > GAS_THRESHOLD) {
    stopRobot();  // Cancel a turn as well as forward movement.

    if (!gasAlarmActive) {
      gasAlarmActive = true;
      tone(BUZZER_PIN, BUZZER_FREQUENCY);
      statusRequested = true;
      statusEvent = "GAS ALARM";  // Immediate alert in the unified report.
    }

    return true;
  }

  if (gasAlarmActive) {
    gasAlarmActive = false;
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, LOW);  // Ensure the buzzer is idle.
    stopRobot();
    resetSensorScan();  // Require a new scan before resuming movement.
    // Invalidate the old snapshot until fresh measurements are available.
    reportedFront = reportedRight = reportedLeft = NOT_READ;
    lastDecision = "WAITING FOR SCAN";
    statusRequested = true;
    statusEvent = "GAS NORMAL - RESCAN";
    return true;
  }

  return false;
}

/*
 * Description: Print the approximate A0 voltage with three decimal places.
 * Inputs: adc - raw reading from 0 to 1023, assuming a 5 V ADC reference.
 * Returns: None.
 */
void printGasVoltage(int adc) {
  unsigned long mv = (adc * 5000UL) / 1023UL;
  unsigned long fraction = mv % 1000UL;
  Serial.print(mv / 1000UL);
  Serial.print('.');
  if (fraction < 100) Serial.print('0');
  if (fraction < 10) Serial.print('0');
  Serial.print(fraction);
  Serial.println(F(" V"));
}

/*
 * Description: Display one coherent status report without delaying sensor sampling.
 * Inputs: None (uses the latest saved scan, gas reading and motor command).
 * Returns: None.
 */
void reportStatus() {
  unsigned long now = millis();
  if (!statusRequested && now - lastStatusReportMs < STATUS_REPORT_MS) {
    return;  // Periodic display only; important events may request it sooner.
  }

  lastStatusReportMs = now;
  statusRequested = false;

  Serial.println();
  Serial.println(F("=== AUTONOMOUS ROBOT STATUS ==="));
  Serial.print(F("Mode: "));
  if (GAS_SENSOR_TEST_MODE) {
    Serial.println(F("GAS TEST"));
  } else if (DISTANCE_CALIBRATION_MODE) {
    Serial.println(F("DISTANCE CALIBRATION"));
  } else {
    Serial.println(F("AUTONOMOUS"));
  }
  Serial.print(F("Event: ")); Serial.println(statusEvent);
  Serial.println(F("Distances (latest completed scan):"));
  Serial.print(F("Front: ")); printDistance(reportedFront);
  Serial.print(F("Right: ")); printDistance(reportedRight);
  Serial.print(F("Left: ")); printDistance(reportedLeft);
  Serial.println();
  Serial.print(F("Gas ADC: ")); Serial.println(gasReading);
  Serial.print(F("Gas Voltage: ")); printGasVoltage(gasReading);
  Serial.print(F("Gas Threshold: ")); Serial.println(GAS_THRESHOLD);
  Serial.print(F("Gas Status: ")); Serial.println(gasAlarmActive ? "ALERT" : "NORMAL");
  Serial.print(F("Buzzer: ")); Serial.println(gasAlarmActive ? "ON" : "OFF");
  Serial.println();
  Serial.print(F("Last Decision: ")); Serial.println(lastDecision);
  Serial.print(F("Robot Movement: ")); Serial.println(movementCommand);
  Serial.print(F("Turn Active: ")); Serial.println(turnActive ? "YES" : "NO");
  Serial.print(F("Last Turn: ")); Serial.println(lastTurnResult);
  Serial.print(F("Completed Turns: ")); Serial.println(completedTurns);
  Serial.println(F("================================"));
  statusEvent = "PERIODIC";
}

// ========== BLOCK 7: MAIN PROGRAM ==========

/*
 * Description: Initialize the hardware and start with motors stopped.
 * Inputs: None.
 * Returns: None.
 */
void setup() {
  Serial.begin(115200);  // Keep each multi-line report short on the serial link.
  initializeMotors();
  stopRobot();
  initializeSensors();
  initializeGasAlarm();
  resetSensorScan();
}

/*
 * Description: Monitor gas, run optional calibration, manage turns,
 *              and select safe movements in autonomous mode.
 * Inputs: None.
 * Returns: None.
 */
void runController() {
  if (handleGasAlarm(false)) {
    return;  // Highest priority: skip all motion logic.
  }

  if (GAS_SENSOR_TEST_MODE) {
    stopRobot();  // Leave only gas monitoring and buzzer active.
    return;
  }

  if (DISTANCE_CALIBRATION_MODE) {
    stopRobot();  // Never move while calibrating distances.
    calibrateDistances();
    handleGasAlarm(false);  // Recheck gas when a sample is due.
    return;
  }

  if (updateTurn()) {
    resetSensorScan();
    return;
  }

  if (isTurning()) {
    return;  // Keep the turn timer running without restarting it.
  }

  bool decisionReady = readNextSensor();

  // Force a fresh gas reading before each new motion decision.
  if (handleGasAlarm(decisionReady)) {
    return;
  }

  if (decisionReady) {
    avoidObstacles();
  }
}


/*
 * Description: Run control logic first, then display one unified status report.
 * Inputs: None.
 * Returns: None.
 */
void loop() {
  runController();  // Motion and gas always take priority over display.
  reportStatus();   // No long delay is used to slow the monitor.
}
