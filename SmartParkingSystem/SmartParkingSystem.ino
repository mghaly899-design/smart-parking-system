#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pins
const int entryServoPin = 2;
const int exitServoPin = 3;
const int trigPin = 4;
const int echoPin = 5;
const int exitPin = 6;
const int slotPins[3] = {7, 8, 9};  // slots 1, 2 and 3
const int buzzerPin = 10;

// Settings
const int CLOSED = 90;
const int ENTRY_OPEN = 0;   // use 180 if the arm moves downwards
const int EXIT_OPEN = 0;    // use 180 if the arm moves downwards
const int CAR_DISTANCE = 7;           // in cm
const unsigned long OPEN_TIME = 500;  // close after half a second

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo entryGate;
Servo exitGate;

unsigned long entryUntil = 0;
unsigned long exitUntil = 0;
unsigned long lastDraw = 0;

// The sensor must detect 5 times in a row to be trusted
bool isCar(int pin) {
  for (int i = 0; i < 5; i++) {
    if (digitalRead(pin) == HIGH) return false;
    delay(2);
  }
  return true;
}

long readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  return pulseIn(echoPin, HIGH, 30000) / 58;
}

// Re-sync the LCD if the text gets scrambled
void fixScreen() {
  lcd.command(0x33);
  delay(5);
  lcd.command(0x33);
  delay(5);
  lcd.command(0x32);
  delay(5);
  lcd.command(0x28);
  lcd.command(0x0C);
  lcd.command(0x06);
  lcd.command(0x02);
  delay(2);
}

void setup() {
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(exitPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  for (int i = 0; i < 3; i++) {
    pinMode(slotPins[i], INPUT_PULLUP);
  }

  // short beep at start-up
  digitalWrite(buzzerPin, HIGH);
  delay(300);
  digitalWrite(buzzerPin, LOW);

  entryGate.attach(entryServoPin);
  exitGate.attach(exitServoPin);
  entryGate.write(CLOSED);
  exitGate.write(CLOSED);

  // find the LCD I2C address automatically
  Wire.begin();
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      lcd = LiquidCrystal_I2C(a, 16, 2);
      break;
    }
  }
  lcd.init();
  lcd.backlight();
}

void loop() {
  // Slots
  bool busy[3];
  int freeSlots = 0;
  for (int i = 0; i < 3; i++) {
    busy[i] = isCar(slotPins[i]);
    if (!busy[i]) freeSlots++;
  }
  bool full = (freeSlots == 0);

  // Screen
  if (millis() - lastDraw >= 300) {
    lastDraw = millis();
    fixScreen();
    lcd.setCursor(0, 0);
    if (full) {
      lcd.print("  PARKING FULL  ");
    } else {
      lcd.print("Free slots: ");
      lcd.print(freeSlots);
      lcd.print("   ");
    }
    lcd.setCursor(0, 1);
    for (int i = 0; i < 3; i++) {
      lcd.print("S");
      lcd.print(i + 1);
      lcd.print(busy[i] ? ":X " : ":- ");
    }
    lcd.print(" ");
  }

  // Buzzer
  if (full && millis() % 600 < 300) {
    digitalWrite(buzzerPin, HIGH);
  } else {
    digitalWrite(buzzerPin, LOW);
  }

  // Gates
  long distance = readDistance();
  if (!full && distance > 0 && distance < CAR_DISTANCE) {
    entryUntil = millis() + OPEN_TIME;
  }
  if (isCar(exitPin)) {
    exitUntil = millis() + OPEN_TIME;
  }
  entryGate.write(millis() < entryUntil ? ENTRY_OPEN : CLOSED);
  exitGate.write(millis() < exitUntil ? EXIT_OPEN : CLOSED);

  Serial.print("Dist: ");
  Serial.println(distance);
  delay(50);
}
