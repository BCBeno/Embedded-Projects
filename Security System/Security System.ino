#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ***** PIN ASSIGNMENTS *****
const int trigPin     = 11;
const int echoPin     = 12;
const int buzzerPin   = 3;
const int encCLK      = 7;
const int encDT       = A2;
const int encSW       = A3;

// ***** USER CONFIGURABLE PASSWORD *****
const int PASSWORD[4] = {0, 0, 0, 1};

// ***** GLOBAL STATE *****
LiquidCrystal_I2C lcd(0x27, 16, 2);

bool    alarmActive     = false;
bool    unlocked        = false;         // true during grace period
unsigned long unlockTime = 0;            // millis() when unlocked
const unsigned long GRACE_PERIOD = 20000; // 20 seconds

int     inputCode[4]    = {0,0,0,1};
int     curDigitIndex   = 0;
int     curDigitValue   = 0;
int     lastCLKState    = HIGH;
unsigned long lastDebounce = 0;

void setup() {
  Serial.begin(9600);

  pinMode(trigPin,   OUTPUT);
  pinMode(echoPin,   INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(encCLK,    INPUT_PULLUP);
  pinMode(encDT,     INPUT_PULLUP);
  pinMode(encSW,     INPUT_PULLUP);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.print("System Ready");
}

void loop() {
  // If we're in the unlocked (grace) period...
  if (unlocked) {
    unsigned long elapsed = millis() - unlockTime;
    if (elapsed < GRACE_PERIOD) {
      // show countdown (optional)
      lcd.setCursor(0,1);
      lcd.print("Unlocked: ");
      lcd.print((GRACE_PERIOD - elapsed) / 1000);
      lcd.print("s ");
      // do not detect
      return;
    } else {
      // grace period over
      unlocked = false;
      lcd.clear();
      lcd.print("System Ready");
      delay(500);
    }
  }

  // Normal detection flow
  if (!alarmActive) {
    float dist = readDistanceCM();
    if (dist > 0 && dist < 20.0) {
      // someone detected → trigger alarm
      alarmActive   = true;
      curDigitIndex = 0;
      curDigitValue = 0;
      memset(inputCode, 0, sizeof(inputCode));
      lcd.clear();
      lcd.print("!! ALARM !!");
      delay(500);
      lcd.clear();
      lcd.print("Enter PIN:");
      updateLCDEntry();
    }
  } else {
    // alarm is active: buzz + accept PIN
    tone(buzzerPin, 1000);
    handleEncoder();
  }
}

// read HC-SR04, return cm, or -1 if out of range
float readDistanceCM() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}

// update the second line of LCD to show entry progress
void updateLCDEntry() {
  lcd.setCursor(0, 1);
  for (int i = 0; i < curDigitIndex; i++) {
    lcd.print('*');
  }
  lcd.print(curDigitValue);
  for (int i = curDigitIndex + 1; i < 4; i++) {
    lcd.print(' ');
  }
}

void handleEncoder() {
  int clkState = digitalRead(encCLK);

  // detect rotation on rising edge
  if (clkState != lastCLKState && clkState == HIGH) {
    int dtState = digitalRead(encDT);
    if (dtState != clkState) curDigitValue = (curDigitValue + 1) % 10;
    else                    curDigitValue = (curDigitValue + 9) % 10;
    updateLCDEntry();
  }
  lastCLKState = clkState;

  // button press = confirm digit
  if (digitalRead(encSW) == LOW) {
    if (millis() - lastDebounce > 200) {
      lastDebounce = millis();
      inputCode[curDigitIndex] = curDigitValue;
      curDigitIndex++;
      if (curDigitIndex < 4) {
        curDigitValue = 0;
        updateLCDEntry();
      } else {
        checkPassword();
      }
    }
    while (digitalRead(encSW) == LOW) { delay(10); }
  }
}

void checkPassword() {
  noTone(buzzerPin);
  bool ok = true;
  for (int i = 0; i < 4; i++) {
    if (inputCode[i] != PASSWORD[i]) { ok = false; break; }
  }

  lcd.clear();
  if (ok) {
    // correct PIN → start grace period
    lcd.print("Welcome!");
    unlocked = true;
    unlockTime = millis();
    alarmActive = false;
  } else {
    // wrong PIN → re-arm
    lcd.print("Wrong PIN");
    delay(1000);
    alarmActive   = true;
    curDigitIndex = 0;
    curDigitValue = 0;
    memset(inputCode, 0, sizeof(inputCode));
    lcd.clear();
    lcd.print("Enter PIN:");
    updateLCDEntry();
    tone(buzzerPin, 1000);
  }
}
