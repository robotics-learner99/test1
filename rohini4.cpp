```cpp
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// ======================================
// BLE CONFIGURATION
// ======================================

#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

#define DEVICE_NAME "Mecha_Mind"

// ======================================
// L298N MOTOR PINS
// ======================================

// LEFT MOTORS
#define ENA 16
#define IN1 18
#define IN2 17

// RIGHT MOTORS
#define ENB 40
#define IN3 38
#define IN4 39

// ======================================
// PWM SETTINGS
// ======================================

#define PWM_FREQ 1000
#define PWM_RESOLUTION 8

int motorSpeed = 200;
int steeringSensitivity = 120;

// ======================================
// BLE VARIABLES
// ======================================

BLEServer *pServer = nullptr;
BLECharacteristic *pCharacteristic = nullptr;

QueueHandle_t commandQueue;

volatile bool deviceConnected = false;

// ======================================
// MOTOR VARIABLES
// ======================================

int leftDirection = 0;
int rightDirection = 0;

int leftPower = 0;
int rightPower = 0;

// ======================================
// SAFETY INITIALIZATION
// ======================================

void safeMotorStartup() {

  // Disable both motor channels FIRST

  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Set all direction pins LOW

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Keep motor driver disabled

  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);
}

// ======================================
// BLE CALLBACKS
// ======================================

class MyServerCallbacks : public BLEServerCallbacks {

  void onConnect(BLEServer *pServer) override {

    deviceConnected = true;

    Serial.println("BLE Connected!");
  }

  void onDisconnect(BLEServer *pServer) override {

    deviceConnected = false;

    Serial.println("BLE Disconnected!");

    BLEDevice::startAdvertising();
  }
};

// ======================================
// BLE COMMAND CALLBACK
// ======================================

class MyCallbacks : public BLECharacteristicCallbacks {

  void onWrite(BLECharacteristic *pCharacteristic) override {

    String rxValue = pCharacteristic->getValue().c_str();

    for (int i = 0; i < rxValue.length(); i++) {

      char command = rxValue[i];

      xQueueSend(commandQueue, &command, 0);
    }
  }
};

// ======================================
// MOTOR CONTROL
// ======================================

void setMotor(
  int pinA,
  int pinB,
  int enablePin,
  int direction,
  int speed
) {

  speed = constrain(speed, 0, 255);

  // Disable channel before changing direction

  ledcWrite(enablePin, 0);

  if (direction == 1) {

    digitalWrite(pinA, HIGH);
    digitalWrite(pinB, LOW);

  }

  else if (direction == -1) {

    digitalWrite(pinA, LOW);
    digitalWrite(pinB, HIGH);

  }

  else {

    digitalWrite(pinA, LOW);
    digitalWrite(pinB, LOW);

    speed = 0;
  }

  ledcWrite(enablePin, speed);
}

// ======================================
// APPLY MOVEMENT
// ======================================

void applyMovement() {

  int leftPWM = (motorSpeed * leftPower) / 255;
  int rightPWM = (motorSpeed * rightPower) / 255;

  setMotor(
    IN1, IN2, ENA,
    leftDirection,
    leftPWM
  );

  setMotor(
    IN3, IN4, ENB,
    rightDirection,
    rightPWM
  );
}

// ======================================
// STOP
// ======================================

void Stop() {

  leftDirection = 0;
  rightDirection = 0;

  leftPower = 0;
  rightPower = 0;

  applyMovement();

  Serial.println("STOP");
}

// ======================================
// FORWARD
// ======================================

void Forward() {

  leftDirection = 1;
  rightDirection = 1;

  leftPower = 255;
  rightPower = 255;

  applyMovement();

  Serial.println("FORWARD");
}

// ======================================
// BACKWARD
// ======================================

void Backward() {

  leftDirection = -1;
  rightDirection = -1;

  leftPower = 255;
  rightPower = 255;

  applyMovement();

  Serial.println("BACKWARD");
}

// ======================================
// LEFT TURN
// ======================================

void Left() {

  leftDirection = -1;
  rightDirection = 1;

  leftPower = 255;
  rightPower = 255;

  applyMovement();

  Serial.println("LEFT");
}

// ======================================
// RIGHT TURN
// ======================================

void Right() {

  leftDirection = 1;
  rightDirection = -1;

  leftPower = 255;
  rightPower = 255;

  applyMovement();

  Serial.println("RIGHT");
}

// ======================================
// DIAGONAL MOVEMENTS
// ======================================

void ForwardLeft() {

  leftDirection = 1;
  rightDirection = 1;

  leftPower = steeringSensitivity;
  rightPower = 255;

  applyMovement();

  Serial.println("FORWARD LEFT");
}

void ForwardRight() {

  leftDirection = 1;
  rightDirection = 1;

  leftPower = 255;
  rightPower = steeringSensitivity;

  applyMovement();

  Serial.println("FORWARD RIGHT");
}

void BackwardLeft() {

  leftDirection = -1;
  rightDirection = -1;

  leftPower = steeringSensitivity;
  rightPower = 255;

  applyMovement();

  Serial.println("BACKWARD LEFT");
}

void BackwardRight() {

  leftDirection = -1;
  rightDirection = -1;

  leftPower = 255;
  rightPower = steeringSensitivity;

  applyMovement();

  Serial.println("BACKWARD RIGHT");
}

// ======================================
// PROCESS COMMANDS
// ======================================

void processCommand(char cmd) {

  Serial.print("Received: ");
  Serial.println(cmd);

  switch (cmd) {

    case 'F':
      Forward();
      break;

    case 'B':
      Backward();
      break;

    case 'L':
      Left();
      break;

    case 'R':
      Right();
      break;

    case 'G':
      ForwardLeft();
      break;

    case 'I':
      ForwardRight();
      break;

    case 'H':
      BackwardLeft();
      break;

    case 'J':
      BackwardRight();
      break;

    case 'S':
      Stop();
      break;

    // SPEED CONTROL

    case '0' ... '9':

      motorSpeed = map(cmd - '0', 0, 9, 0, 255);

      applyMovement();

      Serial.print("Speed: ");
      Serial.println(motorSpeed);

      break;

    case 'q':

      motorSpeed = 255;

      applyMovement();

      Serial.println("MAX SPEED");

      break;

    // STEERING SENSITIVITY

    case 'a' ... 'j':

      steeringSensitivity = map(cmd - 'a', 0, 9, 40, 220);

      Serial.print("Steering: ");
      Serial.println(steeringSensitivity);

      break;
  }
}

// ======================================
// SETUP
// ======================================

void setup() {

  // FIRST: KEEP MOTORS DISABLED

  safeMotorStartup();

  Serial.begin(115200);

  Serial.println("Starting Robot...");

  // PWM INITIALIZATION

  bool pwmA = ledcAttach(ENA, PWM_FREQ, PWM_RESOLUTION);
  bool pwmB = ledcAttach(ENB, PWM_FREQ, PWM_RESOLUTION);

  if (!pwmA || !pwmB) {

    Serial.println("PWM INITIALIZATION FAILED!");

    while (true) {
      digitalWrite(ENA, LOW);
      digitalWrite(ENB, LOW);
      delay(100);
    }
  }

  // KEEP MOTORS OFF

  Stop();

  delay(500);

  // CREATE COMMAND QUEUE

  commandQueue = xQueueCreate(32, sizeof(char));

  if (commandQueue == NULL) {

    Serial.println("QUEUE FAILED!");

    while (true) {
      ledcWrite(ENA, 0);
      ledcWrite(ENB, 0);
      delay(100);
    }
  }

  // BLE INITIALIZATION

  BLEDevice::init(DEVICE_NAME);

  pServer = BLEDevice::createServer();

  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService =
    pServer->createService(SERVICE_UUID);

  pCharacteristic =
    pService->createCharacteristic(
      CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_WRITE_NR
    );

  pCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();

  BLEAdvertising *pAdvertising =
    BLEDevice::getAdvertising();

  pAdvertising->addServiceUUID(SERVICE_UUID);

  pAdvertising->setScanResponse(true);

  BLEDevice::startAdvertising();

  Serial.println("======================");
  Serial.println("MECHA MIND ROBOT");
  Serial.println("MOTORS DISABLED");
  Serial.println("BLE READY");
  Serial.println("======================");
}

// ======================================
// MAIN LOOP
// ======================================

void loop() {

  static bool previousConnectionState = false;

  if (!deviceConnected) {

    if (previousConnectionState) {
      Stop();
    }

    previousConnectionState = false;
  }

  else {

    previousConnectionState = true;

    char command;

    while (xQueueReceive(commandQueue, &command, 0) == pdTRUE) {

      processCommand(command);
    }
  }

  delay(5);
}
