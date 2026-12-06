// Лабораторная работа №6 (23.11.2026, Часть 2, Вариант А) — Мультифункциональная плата HW-262 (74HC595)
// Точная распиновка по методичке (стр. 7 и Приложение Б):
//   LATCH_DIO (ST_CP / RCLK) = D4
//   CLK_DIO   (SH_CP / SCLK) = D7
//   DATA_DIO  (DS    / DIO)  = D8
//
// Принимает по Serial (9600 бод) число от -999 до 9999 и выводит его на 4-разрядный индикатор
// с помощью динамической индикации (мультиплексирования) через два сдвиговых регистра 74HC595.

#define LATCH_DIO 4 // Линия защёлки данных (ST_CP)
#define CLK_DIO   7 // Линия тактирования (SH_CP)
#define DATA_DIO  8 // Линия последовательной передачи данных (DS)

// Коды цифр 0..9 для платы HW-262 (общий анод, активный уровень LOW)
const byte seg_digits[10] = {
  0xC0, 0xF9, 0xA4, 0xB0, 0x99,
  0x92, 0x82, 0xF8, 0x80, 0x90
};
const byte SEG_BLANK = 0xFF; // Погашенный разряд
const byte SEG_MINUS = 0xBF; // Знак минуса (только сегмент G)

// Коды выбора разрядов слева направо (D1..D4)
const byte seg_num[4] = { 0xF1, 0xF2, 0xF4, 0xF8 };

byte displayBuf[4] = { SEG_BLANK, SEG_BLANK, SEG_BLANK, seg_digits[0] };
uint8_t currentDigit = 0;
unsigned long lastMuxUs = 0;

void writeSegmentRaw(byte digitIdx, byte segCode) {
  digitalWrite(LATCH_DIO, LOW);
  shiftOut(DATA_DIO, CLK_DIO, MSBFIRST, segCode);
  shiftOut(DATA_DIO, CLK_DIO, MSBFIRST, seg_num[digitIdx]);
  digitalWrite(LATCH_DIO, HIGH);
}

void setDisplayNumber(long num) {
  for (uint8_t i = 0; i < 4; i++) displayBuf[i] = SEG_BLANK;
  if (num > 9999) num = 9999;
  if (num < -999) num = -999;

  bool neg = (num < 0);
  unsigned long val = neg ? (unsigned long)(-num) : (unsigned long)num;

  if (val == 0) {
    displayBuf[3] = seg_digits[0];
  } else {
    int idx = 3;
    while (val > 0 && idx >= 0) {
      displayBuf[idx--] = seg_digits[val % 10];
      val /= 10;
    }
    if (neg && idx >= 0) {
      displayBuf[idx] = SEG_MINUS;
    }
  }
}

void setup() {
  pinMode(LATCH_DIO, OUTPUT);
  pinMode(CLK_DIO, OUTPUT);
  pinMode(DATA_DIO, OUTPUT);
  Serial.begin(9600);

  setDisplayNumber(0);
  Serial.println("HW-262 (74HC595) готов! Введите число (-999..9999) и нажмите Enter:");
}

void loop() {
  // Динамическое мультиплексирование разрядов каждые 2 мс (~125 Гц на весь дисплей)
  unsigned long nowUs = micros();
  if (nowUs - lastMuxUs >= 2000UL) {
    lastMuxUs = nowUs;
    writeSegmentRaw(currentDigit, displayBuf[currentDigit]);
    currentDigit = (currentDigit + 1) % 4;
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
        Serial.print("Выведено на HW-262: ");
        Serial.println(num);
      }
    }
  }
}
