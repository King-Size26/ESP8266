/*
  By King-Size26
  Mors Kodu Çözücü - ESP8266
  ---------------------------
  Nokta butonu  : D6 = GPIO12
  Çizgi butonu  : D7 = GPIO13
  Reset butonu  : D3 = GPIO0
  Buzzer/PAM    : D5 = GPIO14
  LCD SDA       : D2 = GPIO4
  LCD SCL       : D1 = GPIO5
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define BTN_DOT     12    // D6
#define BTN_DASH    13    // D7
#define BTN_RESET   0     // D3
#define BUZZER_PIN  14    // D5

#define LETTER_GAP_MS  1500
#define WORD_GAP_MS    3000

LiquidCrystal_I2C lcd(0x27, 16, 2);

const char* morseCodes[] = {
  ".-","-...","-.-.","-..",".","..-.","--.","....",
  "..",".---","-.-",".-..","--","-.","---",".--.",
  "--.-",".-.","...","-","..-","...-",".--","-..-",
  "-.--","--.."
};

String currentMorse = "";
String displayText  = "";
unsigned long lastPressTime = 0;
bool waiting = false;

char decodeMorse(const String& code) {
  for (int i = 0; i < 26; i++) {
    if (code == morseCodes[i]) return 'A' + i;
  }
  if (code == ".----") return '1';
  if (code == "..---") return '2';
  if (code == "...--") return '3';
  if (code == "....-") return '4';
  if (code == ".....") return '5';
  if (code == "-....") return '6';
  if (code == "--...") return '7';
  if (code == "---..") return '8';
  if (code == "----.") return '9';
  if (code == "-----") return '0';
  return '?';
}

void updateLCD() {
  lcd.clear();
  String show = displayText;
  if (show.length() > 16) show = show.substring(show.length() - 16);
  lcd.setCursor(0, 0);
  lcd.print(show);
  lcd.setCursor(0, 1);
  String m = currentMorse;
  if (m.length() > 16) m = m.substring(m.length() - 16);
  lcd.print(m);
}

void commitLetter() {
  if (currentMorse.length() == 0) return;
  char ch = decodeMorse(currentMorse);
  displayText += ch;
  if (displayText.length() > 32) displayText = displayText.substring(displayText.length() - 32);
  currentMorse = "";
  tone(BUZZER_PIN, 1200, 80);
  updateLCD();
}

void doReset() {
  displayText  = "";
  currentMorse = "";
  waiting = false;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("   TEMIZLENDI  ");
  tone(BUZZER_PIN, 500, 300);
  delay(800);
  lcd.clear();
}

void setup() {
  pinMode(BTN_DOT,   INPUT_PULLUP);
  pinMode(BTN_DASH,  INPUT_PULLUP);
  pinMode(BTN_RESET, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(4, 5);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("  MORS COZUCU  ");
  lcd.setCursor(0, 1);
  lcd.print("  . - . - . -  ");
  delay(1500);
  lcd.clear();
}

void loop() {
  bool dotPressed   = (digitalRead(BTN_DOT)   == LOW);
  bool dashPressed  = (digitalRead(BTN_DASH)  == LOW);
  bool resetPressed = (digitalRead(BTN_RESET) == LOW);

  // Reset butonu
  if (resetPressed) {
    doReset();
    while (digitalRead(BTN_RESET) == LOW) delay(10);
    return;
  }

  // Nokta
  if (dotPressed) {
    tone(BUZZER_PIN, 900, 120);
    while (digitalRead(BTN_DOT) == LOW) delay(5);
    currentMorse += ".";
    lastPressTime = millis();
    waiting = true;
    updateLCD();
  }

  // Çizgi
  if (dashPressed) {
    tone(BUZZER_PIN, 600, 350);
    while (digitalRead(BTN_DASH) == LOW) delay(5);
    currentMorse += "-";
    lastPressTime = millis();
    waiting = true;
    updateLCD();
  }

  // Zaman aşımı kontrolü
  if (waiting && currentMorse.length() > 0) {
    unsigned long elapsed = millis() - lastPressTime;
    if (elapsed >= WORD_GAP_MS) {
      commitLetter();
      if (displayText.length() > 0 && displayText[displayText.length()-1] != ' ') {
        displayText += ' ';
        updateLCD();
      }
      waiting = false;
    } else if (elapsed >= LETTER_GAP_MS) {
      commitLetter();
      waiting = false;
    }
  }
}
