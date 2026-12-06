// Лабораторная работа №3 (Часть 3) — Клавиатура 4x4 по внешнему прерыванию
// + Пьезоизлучатель (подтверждение звуком) + LCD 1602 по I2C (вывод нажатой кнопки)
//
// Схема сложения сигналов на диодах:
//   - Строки (Rows):  D4, D5, D6, D7 (INPUT_PULLUP)
//   - Столбцы (Cols): D8, D9, D10, D11 (в режиме ожидания все OUTPUT LOW)
//   - Диоды (4 шт, напр. 1N4148): КАТОДЫ (полоски) к строкам D4..D7, АНОДЫ вместе к пину D2 (INPUT_PULLUP)
//   - При нажатии любой кнопки её строка просаживается в LOW и через диод тянет D2 в LOW -> прерывание INT0!
//   - Пьезоизлучатель: D3 (+) и GND (-)
//   - Дисплей LCD 1602 I2C: SDA -> A4, SCL -> A5, VCC -> 5V, GND -> GND

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define PIN_IRQ    2
#define PIN_BUZZER 3

const uint8_t ROW_PINS[4] = {4, 5, 6, 7};
const uint8_t COL_PINS[4] = {8, 9, 10, 11};

const char KEYMAP[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// Если экран не показывает текст, попробуйте поменять адрес 0x27 на 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);

volatile bool keyInterruptFlag = false;
String historyLine = "";

void keypadISR() {
  keyInterruptFlag = true;
}

// Перевести все столбцы в режим ожидания прерывания (все LOW)
void setColsIdle() {
  for (uint8_t c = 0; c < 4; c++) {
    pinMode(COL_PINS[c], OUTPUT);
    digitalWrite(COL_PINS[c], LOW);
  }
}

// Сканирование матрицы: по одному столбцу ставим в OUTPUT LOW, остальные — INPUT (Hi-Z),
// чтобы не было короткого замыкания при нажатии нескольких кнопок
char scanMatrix() {
  for (uint8_t c = 0; c < 4; c++) {
    for (uint8_t k = 0; k < 4; k++) {
      pinMode(COL_PINS[k], INPUT);
    }
    pinMode(COL_PINS[c], OUTPUT);
    digitalWrite(COL_PINS[c], LOW);
    delayMicroseconds(20);

    for (uint8_t r = 0; r < 4; r++) {
      if (digitalRead(ROW_PINS[r]) == LOW) {
        setColsIdle();
        return KEYMAP[r][c];
      }
    }
  }
  setColsIdle();
  return '\0';
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_IRQ, INPUT_PULLUP);

  for (uint8_t r = 0; r < 4; r++) {
    pinMode(ROW_PINS[r], INPUT_PULLUP);
  }
  setColsIdle();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Key pressed: -  ");
  lcd.setCursor(0, 1);
  lcd.print("Ready...        ");

  attachInterrupt(digitalPinToInterrupt(PIN_IRQ), keypadISR, FALLING);
  Serial.println("Клавиатура по прерыванию готова.");
}

void loop() {
  if (!keyInterruptFlag) return;

  // Временно отключаем прерывание на время антидребезга и сканирования
  detachInterrupt(digitalPinToInterrupt(PIN_IRQ));
  delay(25); // Антидребезг контактов

  char key = scanMatrix();
  if (key != '\0') {
    // Звуковое подтверждение нажатия
    tone(PIN_BUZZER, 1800, 80);

    // Вывод в Serial
    Serial.print("Нажата кнопка: ");
    Serial.println(key);

    // Вывод на LCD 1602
    lcd.setCursor(0, 0);
    lcd.print("Key pressed: ");
    lcd.print(key);
    lcd.print("  ");

    if (key == '*') {
      historyLine = ""; // Звёздочка очищает вторую строку
    } else {
      historyLine += key;
      if (historyLine.length() > 16) {
        historyLine = historyLine.substring(historyLine.length() - 16);
      }
    }
    lcd.setCursor(0, 1);
    lcd.print(historyLine);
    for (int i = historyLine.length(); i < 16; i++) lcd.print(' ');

    // Ждём отпускания клавиши, чтобы не было ложных повторов
    unsigned long waitStart = millis();
    while (digitalRead(PIN_IRQ) == LOW && (millis() - waitStart < 1500)) {
      delay(10);
    }
    delay(30);
  }

  keyInterruptFlag = false;
  EIFR = bit(INTF0); // Сброс накопившегося флага прерывания INT0
  attachInterrupt(digitalPinToInterrupt(PIN_IRQ), keypadISR, FALLING);
}
