#include <Arduino.h>
#include <BleGamepad.h>

#define NAME_DEVICE "ESP32 Joystick"

const int PIN_X_CLK = 25;
const int PIN_X_DT  = 26;
const int PIN_Y_CLK = 27;
const int PIN_Y_DT  = 14;

const int PIN_LED_RIGHT = 32;
const int PIN_LED_LEFT  = 16;
const int PIN_LED_UP    = 18;
const int PIN_LED_DOWN  = 19;

const int ENCODER_STEP_SCALER = 200;

constexpr uint16_t HID_MIN = 0;
constexpr uint16_t HID_MAX = 32767;
constexpr uint16_t HID_CENTER = 16383;

constexpr long CNT_MAX = 81;
constexpr long CNT_MIN = -81;

BleGamepad gamepad(NAME_DEVICE, "ESP32 Joystick", 100);

volatile long xPosition = 0, yPosition = 0;

volatile int xLastState = 0;
volatile int yLastState = 0;

volatile bool ledRightOn = false, ledLeftOn = false, ledUpOn = false, ledDownOn = false;
volatile uint32_t ledRightTime = 0, ledLeftTime = 0, ledUpTime = 0, ledDownTime = 0;
const uint32_t LED_DURATION_MS = 200;

void IRAM_ATTR readEncoderX() {
  static uint32_t lastTime = 0;
  uint32_t now = micros();
  if (now - lastTime < 1000) return; 
  lastTime = now;
  
  int clk = digitalRead(PIN_X_CLK);
  int dt = digitalRead(PIN_X_DT);
  
  if (clk == HIGH && xLastState == LOW) {
    if (dt == LOW) {
      if (xPosition < CNT_MAX) xPosition++;
      digitalWrite(PIN_LED_RIGHT, HIGH);
      ledRightOn = true;
      ledRightTime = millis();
    } else {
      if (xPosition > CNT_MIN) xPosition--;
      digitalWrite(PIN_LED_LEFT, HIGH);
      ledLeftOn = true;
      ledLeftTime = millis();
    }
  }
  xLastState = clk;
}

void IRAM_ATTR readEncoderY() {
  static uint32_t lastTime = 0;
  uint32_t now = micros();
  if (now - lastTime < 1000) return;
  lastTime = now;
  
  int clk = digitalRead(PIN_Y_CLK);
  int dt = digitalRead(PIN_Y_DT);
  
  if (clk == HIGH && yLastState == LOW) {
    if (dt == LOW) {
      if (yPosition < CNT_MAX) yPosition++;
      digitalWrite(PIN_LED_UP, HIGH);
      ledUpOn = true;
      ledUpTime = millis();
    } else {
      if (yPosition > CNT_MIN) yPosition--;
      digitalWrite(PIN_LED_DOWN, HIGH);
      ledDownOn = true;
      ledDownTime = millis();
    }
  }
  yLastState = clk;
}
void centerEncoders() {
  noInterrupts();
  xPosition = 0;
  yPosition = 0;
  interrupts();
  Serial.println("Encoders centered to position 0");
}

void setup() {
  Serial.begin(115200);
  
  pinMode(PIN_X_CLK, INPUT_PULLUP);
  pinMode(PIN_X_DT,  INPUT_PULLUP);
  pinMode(PIN_Y_CLK, INPUT_PULLUP);
  pinMode(PIN_Y_DT,  INPUT_PULLUP);

  pinMode(PIN_LED_RIGHT, OUTPUT);
  pinMode(PIN_LED_LEFT, OUTPUT);
  pinMode(PIN_LED_UP, OUTPUT);
  pinMode(PIN_LED_DOWN, OUTPUT);

  digitalWrite(PIN_LED_RIGHT, LOW);
  digitalWrite(PIN_LED_LEFT, LOW);
  digitalWrite(PIN_LED_UP, LOW);
  digitalWrite(PIN_LED_DOWN, LOW);

  xLastState = digitalRead(PIN_X_CLK);
  yLastState = digitalRead(PIN_Y_CLK);

  attachInterrupt(digitalPinToInterrupt(PIN_X_CLK), readEncoderX, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_Y_CLK), readEncoderY, CHANGE);
  centerEncoders();

  BleGamepadConfiguration cfg;
  cfg.setAutoReport(false);
  cfg.setControllerType(CONTROLLER_TYPE_GAMEPAD);
  gamepad.begin(&cfg);
  
  Serial.println("Setup completo.");
}

void loop() {
  if (!gamepad.isConnected()) { 
    delay(20); 
    return; 
  }

  uint32_t currentTime = millis();
  
  if (ledRightOn && (currentTime - ledRightTime >= LED_DURATION_MS)) {
    digitalWrite(PIN_LED_RIGHT, LOW);
    ledRightOn = false;
  }
  if (ledLeftOn && (currentTime - ledLeftTime >= LED_DURATION_MS)) {
    digitalWrite(PIN_LED_LEFT, LOW);
    ledLeftOn = false;
  }
  if (ledUpOn && (currentTime - ledUpTime >= LED_DURATION_MS)) {
    digitalWrite(PIN_LED_UP, LOW);
    ledUpOn = false;
  }
  if (ledDownOn && (currentTime - ledDownTime >= LED_DURATION_MS)) {
    digitalWrite(PIN_LED_DOWN, LOW);
    ledDownOn = false;
  }

  noInterrupts();
  long cx = xPosition;
  long cy = yPosition;
  interrupts();

  int32_t xRaw = HID_CENTER + (cx * ENCODER_STEP_SCALER);
  int32_t yRaw = HID_CENTER + (cy * ENCODER_STEP_SCALER);
  uint16_t xHid = constrain(xRaw, HID_MIN, HID_MAX);
  uint16_t yHid = constrain(yRaw, HID_MIN, HID_MAX);

  gamepad.setX(xHid);
  gamepad.setY(yHid);
  
  static uint32_t lastPrintTime = 0;
  if (millis() - lastPrintTime > 300) {
    Serial.print("X: ");
    Serial.print(cx);
    Serial.print(" (CLK:");
    Serial.print(digitalRead(PIN_X_CLK));
    Serial.print(", DT:");
    Serial.print(digitalRead(PIN_X_DT));
    Serial.print(")  Y: ");
    Serial.print(cy);
    Serial.print(" (CLK:");
    Serial.print(digitalRead(PIN_Y_CLK));
    Serial.print(", DT:");
    Serial.print(digitalRead(PIN_Y_DT));
    Serial.print(")");
    
    Serial.println();
    
    lastPrintTime = millis();
  }

  gamepad.sendReport();
  delay(10);
}