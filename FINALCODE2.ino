#include <Keypad.h>
#include <LiquidCrystal.h>

// =============================
// === LCD CONNECTION (16x2) ===
// =============================
// RS → 12, EN → 11, D4 → 5, D5 → 4, D6 → 3, D7 → 2
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// =============================
// === KEYPAD CONFIGURATION ===
// =============================
const byte ROWS = 4;
const byte COLS = 3;
char keys[ROWS][COLS] = {
  {'S', '2', '3'},
  {'F', '5', '6'},
  {'G', '8', '9'},
  {'*', '0', '#'}
};
byte rowPins[ROWS] = {24, 25, 26, 27};
byte colPins[COLS] = {28, 29, 30};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// =============================
// === BTS7960 MOTOR DRIVER ===
// =============================
int RPWM = 9;
int LPWM = 10;
int R_EN = 22;
int L_EN = 23;

// =============================
// === FLOOR & SPEED SETTINGS ===
// =============================
int currentFloor = 0;
int motorSpeed = 200;

// Time durations (ms)
int time_0to1_up = 2900;
int time_1to2_up = 2000;
int time_0to2_up = 4900;
int time_2to1_down = 1500;
int time_1to0_down = 2800;
int time_2to0_down = 5900;

// Human detection flag
bool humanDetected = false;

// =============================
// === SETUP ===
// =============================
void setup() {
  Serial.begin(9600);

  // LCD setup
  lcd.begin(16, 2);
  lcd.print("Smart Elevator");
  delay(2000);
  lcd.clear();
  lcd.print("Current: Ground");

  // Motor setup
  pinMode(RPWM, OUTPUT);
  pinMode(LPWM, OUTPUT);
  pinMode(R_EN, OUTPUT);
  pinMode(L_EN, OUTPUT);
  digitalWrite(R_EN, HIGH);
  digitalWrite(L_EN, HIGH);

  Serial.println("System Ready: Use keypad (G, F, S)");
}

// =============================
// === MAIN LOOP ===
// =============================
void loop() {
  // --- Receive human detection signal ---
  if (Serial.available() > 0) {
    char signal = Serial.read();
    humanDetected = (signal == '1');
  }

  // --- Read keypad ---
  char key = keypad.getKey();
  if (key) {
    int targetFloor = -1;

    if (key == 'G') targetFloor = 0;
    else if (key == 'F') targetFloor = 1;
    else if (key == 'S') targetFloor = 2;

    if (targetFloor != -1) {
      if (humanDetected) {
        if (targetFloor != currentFloor) {
          lcd.clear();
          lcd.print("Moving...");
          moveToFloor(targetFloor);
          currentFloor = targetFloor;
        } else {
          lcd.clear();
          lcd.print("Already Here!");
        }
      } else {
        lcd.clear();
        lcd.print("No Human Found!");
        Serial.println("Human not detected — elevator locked.");
      }
    }
  }

  // --- Update LCD with current floor ---
  lcd.setCursor(0, 1);
  if (currentFloor == 0) lcd.print("Floor: Ground   ");
  else if (currentFloor == 1) lcd.print("Floor: First    ");
  else if (currentFloor == 2) lcd.print("Floor: Second   ");
}

// =============================
// === MOVE FUNCTION ===
// =============================
void moveToFloor(int target) {
  int travelTime = 0;

  if (currentFloor == 0 && target == 1) travelTime = time_0to1_up;
  else if (currentFloor == 1 && target == 2) travelTime = time_1to2_up;
  else if (currentFloor == 0 && target == 2) travelTime = time_0to2_up;
  else if (currentFloor == 2 && target == 1) travelTime = time_2to1_down;
  else if (currentFloor == 1 && target == 0) travelTime = time_1to0_down;
  else if (currentFloor == 2 && target == 0) travelTime = time_2to0_down;

  // Direction
  if (target > currentFloor) {
    Serial.println("Going UP...");
    analogWrite(RPWM, 0);
    analogWrite(LPWM, motorSpeed);
  } else {
    Serial.println("Going DOWN...");
    analogWrite(RPWM, motorSpeed);
    analogWrite(LPWM, 0);
  }

  delay(travelTime);

  // Stop
  analogWrite(RPWM, 0);
  analogWrite(LPWM, 0);
  delay(300);
  digitalWrite(RPWM, LOW);
  digitalWrite(LPWM, LOW);
  delay(300);

  lcd.clear();
  lcd.print("Arrived at Floor");
  delay(1500);
  lcd.clear();
}
