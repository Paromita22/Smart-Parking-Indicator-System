// Smart Parking Indicator System
// Computer Interfacing Laboratory (CSE-4102), BUP
// Board: Arduino Uno R3
// Libraries: Servo, Wire, LiquidCrystal_I2C

#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ----- PINS -----
const int IR1 = 2;        // length sensor (farthest from gate)
const int IR2 = 3;        // length sensor (middle)
const int IR3 = 5;        // entry/exit detection sensor (after the gate)
const int IR4 = 4;        // main entry sensor (closest to gate)
const int SERVO_PIN = 9;  // PWM pin for gate servo
const int LED_PIN = 13;   // LED lights while gate is open

// ----- CAPACITY -----
const int MAX_BIKE = 5;
const int MAX_CAR = 3;
const int MAX_BUS = 2;
const int TOTAL_CAPACITY = MAX_BIKE + MAX_CAR + MAX_BUS;

// ----- TIMING (ms) -----
const unsigned long CLASSIFICATION_DELAY = 1500; // time to watch length sensors
const unsigned long GATE_TIMEOUT = 5000;         // max time gate stays open
const unsigned long DEBOUNCE_MS = 50;

// ----- OBJECTS -----
Servo gate;
LiquidCrystal_I2C lcd(0x27, 16, 2); // change to 0x3F if LCD stays blank

// ----- STATE -----
enum Mode { IDLE, ENTRY_ARMED, EXIT_ARMED };
Mode mode = IDLE;

int bikeCount = 0;
int carCount = 0;
int busCount = 0;

bool seen1 = false, seen2 = false, seen4 = false;
bool p3 = false, p4 = false;        // previous states of IR3 and IR4
bool gateOpen = false;
bool passedIR3 = false;
unsigned long armedTime = 0;
unsigned long gateTime = 0;
int pendingType = 0;                // vehicle type waiting to pass the gate

// ----- HELPERS -----

// IR modules give LOW when an object is detected
bool blocked(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(DEBOUNCE_MS);
    return digitalRead(pin) == LOW;
  }
  return false;
}

void servoOpen()  { gate.write(0); }
void servoClose() { gate.write(90); }

void ledOn() {               // open gate + LED on
  servoOpen();
  digitalWrite(LED_PIN, HIGH);
  gateOpen = true;
  gateTime = millis();
}

void ledOff() {              // close gate + LED off
  servoClose();
  digitalWrite(LED_PIN, LOW);
  gateOpen = false;
}

void showLCD() {
  lcd.init();                // re-init to prevent display noise
  lcd.backlight();
  // Row 1: Bike and Car
  lcd.setCursor(0, 0);
  lcd.print("B:"); lcd.print(bikeCount);
  lcd.print("/"); lcd.print(MAX_BIKE);
  lcd.print(" C:"); lcd.print(carCount);
  lcd.print("/"); lcd.print(MAX_CAR);
  // Row 2: Bus and Total
  lcd.setCursor(0, 1);
  int tot = bikeCount + carCount + busCount;
  lcd.print("Bus:"); lcd.print(busCount);
  lcd.print("/"); lcd.print(MAX_BUS);
  lcd.print(" T:"); lcd.print(tot);
  lcd.print("/"); lcd.print(TOTAL_CAPACITY);
}

void showMessage(const char* msg) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(msg);
  delay(1500);
  showLCD();
}

void addBike() { bikeCount++; }
void addCar()  { carCount++; }
void addBus()  { busCount++; }

void removeVehicle(int type) {
  if (type == 1 && busCount > 0) busCount--;
  else if (type == 2 && carCount > 0) carCount--;
  else if (type == 3 && bikeCount > 0) bikeCount--;
  // fallback: if that type is already 0, remove any vehicle
  else if (bikeCount > 0) bikeCount--;
  else if (carCount > 0) carCount--;
  else if (busCount > 0) busCount--;
}

void clearSeen() {
  seen1 = false; seen2 = false; seen4 = false;
}

// Returns: 1 = Bus, 2 = Car, 3 = Bike
int determineType() {
  if (seen1 && seen2 && seen4) return 1;  // longest vehicle
  if (seen2 && seen4) return 2;
  if (seen4) return 3;                    // shortest vehicle
  return 3;                               // default fallback
}

void updateSeen() {
  if (blocked(IR1)) seen1 = true;
  if (blocked(IR2)) seen2 = true;
  if (blocked(IR4)) seen4 = true;
}

void resetToIdle() {
  ledOff();
  clearSeen();
  passedIR3 = false;
  pendingType = 0;
  mode = IDLE;
  showLCD();
}

// ----- SETUP -----
void setup() {
  Serial.begin(115200);
  pinMode(IR1, INPUT_PULLUP);
  pinMode(IR2, INPUT_PULLUP);
  pinMode(IR3, INPUT_PULLUP);
  pinMode(IR4, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);

  gate.attach(SERVO_PIN);
  servoClose();
  digitalWrite(LED_PIN, LOW);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.print("System Ready");
  delay(1000);
  showLCD();

  p3 = blocked(IR3);   // save initial states to avoid false triggers
  p4 = blocked(IR4);
}

// ----- MAIN LOOP -----
void loop() {
  bool r3 = blocked(IR3);
  bool r4 = blocked(IR4);

  switch (mode) {

    case IDLE:
      // Entry: IR4 just became blocked
      if (r4 && !p4) {
        clearSeen();
        armedTime = millis();
        mode = ENTRY_ARMED;
        Serial.println("Entry detected");
      }
      // Exit: IR3 just became blocked
      else if (r3 && !p3) {
        if (bikeCount + carCount + busCount == 0) {
          showMessage("NO VEHICLE");
          resetToIdle();
        } else {
          clearSeen();
          armedTime = millis();
          mode = EXIT_ARMED;
          ledOn();
          Serial.println("Exit detected");
        }
      }
      break;

    case ENTRY_ARMED:
      if (pendingType == 0) {
        // Step 1: watch length sensors, then classify
        updateSeen();
        if (millis() - armedTime >= CLASSIFICATION_DELAY) {
          int type = determineType();
          Serial.print("Type: "); Serial.println(type);

          bool canEnter = true;
          if (type == 1 && busCount >= MAX_BUS) canEnter = false;
          if (type == 2 && carCount >= MAX_CAR) canEnter = false;
          if (type == 3 && bikeCount >= MAX_BIKE) canEnter = false;

          if (!canEnter) {
            showMessage("FULL NO ENTRY");
            resetToIdle();
          } else {
            pendingType = type;
            ledOn();             // open gate
          }
        }
      } else {
        // Step 2: wait for the vehicle to pass IR3, then count it
        if (r3) passedIR3 = true;
        if ((passedIR3 && !r3) || millis() - gateTime > GATE_TIMEOUT) {
          if (passedIR3) {
            if (pendingType == 1) addBus();
            else if (pendingType == 2) addCar();
            else addBike();
          }
          resetToIdle();
        }
      }
      break;

    case EXIT_ARMED:
      // Leaving vehicle passes the length sensors again
      updateSeen();
      if (millis() - armedTime >= CLASSIFICATION_DELAY && !r4 && seen4) {
        removeVehicle(determineType());
        resetToIdle();
      } else if (millis() - gateTime > GATE_TIMEOUT) {
        if (seen4) removeVehicle(determineType());
        resetToIdle();
      }
      break;
  }

  p3 = r3;
  p4 = r4;
}
