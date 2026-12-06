// Лабораторная работа №6 (23.11.2026, Часть 2, Вариант Б) — Макет 4x7-seg на транзисторах
// Точная распиновка по методичке (стр. 4 и Приложение Б):
//   Сегменты: G=5, C=6, DP=7, D=8, E=9, B=10, F=11, A=12 (через резисторы 220-330 Ом)
//   Разряды:  D1=13, D2=3, D3=2, D4=4 (через ключи на транзисторах BC807)
//
// В схеме из методички стоят PNP-транзисторы BC807 (открываются LOW) и общий анод (сегмент горит от LOW).
// Если на твоём макете транзисторы NPN (общий катод), поменяй DIGIT_ON на HIGH и SEG_ON на HIGH.

#define PIN_G  5
#define PIN_C  6
#define PIN_DP 7
#define PIN_D  8
#define PIN_E  9
#define PIN_B  10
#define PIN_F  11
#define PIN_A  12

#define DIGIT1_PIN 13
#define DIGIT2_PIN 3
#define DIGIT3_PIN 2
#define DIGIT4_PIN 4

// Логические уровни включения для схемы с PNP BC807 (общий анод)
#define DIGIT_ON  LOW
#define DIGIT_OFF HIGH
#define SEG_ON    LOW
#define SEG_OFF   HIGH

// Порядок сегментов в массиве: A, B, C, D, E, F, G, DP
const uint8_t SEG_PINS[8]   = { PIN_A, PIN_B, PIN_C, PIN_D, PIN_E, PIN_F, PIN_G, PIN_DP };
const uint8_t DIGIT_PINS[4] = { DIGIT1_PIN, DIGIT2_PIN, DIGIT3_PIN, DIGIT4_PIN };

// Битовая маска: бит 0=A, 1=B, 2=C, 3=D, 4=E, 5=F, 6=G, 7=DP
const uint8_t DIGIT_MAP[10] = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111  // 9
};
const uint8_t SEG_BLANK = 0b00000000;
const uint8_t SEG_MINUS = 0b01000000;

uint8_t displayBuf[4] = { SEG_BLANK, SEG_BLANK, SEG_BLANK, DIGIT_MAP[0] };
uint8_t currentDigit = 0;
unsigned long lastMuxUs = 0;

void setDisplayNumber(long num) {
  for (uint8_t i = 0; i < 4; i++) displayBuf[i] = SEG_BLANK;
  if (num > 9999) num = 9999;
  if (num < -999) num = -999;

  bool neg = (num < 0);
  unsigned long val = neg ? (unsigned long)(-num) : (unsigned long)num;

  if (val == 0) {
    displayBuf[3] = DIGIT_MAP[0];
  } else {
    int idx = 3;
    while (val > 0 && idx >= 0) {
      displayBuf[idx--] = DIGIT_MAP[val % 10];
      val /= 10;
    }
    if (neg && idx >= 0) {
      displayBuf[idx] = SEG_MINUS;
    }
  }
}

void refreshMultiplex() {
  // 1. Гасим все разряды перед сменой сегментов (убираем паразитную засветку)
  for (uint8_t d = 0; d < 4; d++) {
    digitalWrite(DIGIT_PINS[d], DIGIT_OFF);
  }

  // 2. Выставляем уровни сегментов для текущей цифры
  uint8_t mask = displayBuf[currentDigit];
  for (uint8_t s = 0; s < 8; s++) {
    bool active = (mask & (1 << s)) != 0;
    digitalWrite(SEG_PINS[s], active ? SEG_ON : SEG_OFF);
  }

  // 3. Включаем текущий разряд
  digitalWrite(DIGIT_PINS[currentDigit], DIGIT_ON);
  currentDigit = (currentDigit + 1) % 4;
}

void setup() {
  for (uint8_t s = 0; s < 8; s++) {
    pinMode(SEG_PINS[s], OUTPUT);
    digitalWrite(SEG_PINS[s], SEG_OFF);
  }
  for (uint8_t d = 0; d < 4; d++) {
    pinMode(DIGIT_PINS[d], OUTPUT);
    digitalWrite(DIGIT_PINS[d], DIGIT_OFF);
  }
  Serial.begin(9600);

  setDisplayNumber(0);
  Serial.println("Макет 4x7-seg (транзисторы) готов! Введите число (-999..9999):");
}

void loop() {
  unsigned long nowUs = micros();
  if (nowUs - lastMuxUs >= 2000UL) {
    lastMuxUs = nowUs;
    refreshMultiplex();
  }

  if (Serial.available() > 0) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) {
      long num = s.toInt();
      if (num < -999 || num > 9999) {
        Serial.println("Ошибка: допустимый диапазон -999..9999.");
      } else {
        setDisplayNumber(num);
        Serial.print("Выведено на 4x7-seg: ");
        Serial.println(num);
      }
    }
  }
}
