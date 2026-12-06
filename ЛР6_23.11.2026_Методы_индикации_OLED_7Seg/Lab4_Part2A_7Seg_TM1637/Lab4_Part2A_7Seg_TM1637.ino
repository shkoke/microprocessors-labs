// Лабораторная работа №4 (Часть 2, вариант А) — 4-разрядный 7-сегментник TM1637 (4 провода)
// Реализация протокола TM1637 напрямую без сторонних библиотек (bit-banging).
// Подключение:
//   VCC -> 5V, GND -> GND, CLK -> D2, DIO -> D3

#define PIN_CLK 2
#define PIN_DIO 3

// Таблица сегментов 0..9 (бит 0=A, 1=B, 2=C, 3=D, 4=E, 5=F, 6=G)
const uint8_t DIGIT_MAP[10] = {
  0x3F, // 0
  0x06, // 1
  0x5B, // 2
  0x4F, // 3
  0x66, // 4
  0x6D, // 5
  0x7D, // 6
  0x07, // 7
  0x7F, // 8
  0x6F  // 9
};
const uint8_t SEG_BLANK = 0x00;
const uint8_t SEG_MINUS = 0x40; // Только сегмент G

void tmStart() {
  digitalWrite(PIN_CLK, HIGH);
  digitalWrite(PIN_DIO, HIGH);
  delayMicroseconds(5);
  digitalWrite(PIN_DIO, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_CLK, LOW);
}

void tmStop() {
  digitalWrite(PIN_CLK, LOW);
  digitalWrite(PIN_DIO, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_CLK, HIGH);
  delayMicroseconds(5);
  digitalWrite(PIN_DIO, HIGH);
  delayMicroseconds(5);
}

bool tmWriteByte(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(PIN_CLK, LOW);
    digitalWrite(PIN_DIO, (b & 0x01) ? HIGH : LOW);
    delayMicroseconds(5);
    digitalWrite(PIN_CLK, HIGH);
    delayMicroseconds(5);
    b >>= 1;
  }
  // Читаем бит ACK на 9-м такте
  digitalWrite(PIN_CLK, LOW);
  pinMode(PIN_DIO, INPUT_PULLUP);
  delayMicroseconds(5);
  digitalWrite(PIN_CLK, HIGH);
  bool ack = (digitalRead(PIN_DIO) == LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_CLK, LOW);
  pinMode(PIN_DIO, OUTPUT);
  return ack;
}

void displaySegments(const uint8_t segs[4]) {
  // 1. Команда записи с автоинкрементом адреса (0x40)
  tmStart();
  tmWriteByte(0x40);
  tmStop();

  // 2. Начальный адрес 0xC0 + 4 байта данных разрядов
  tmStart();
  tmWriteByte(0xC0);
  for (uint8_t i = 0; i < 4; i++) {
    tmWriteByte(segs[i]);
  }
  tmStop();

  // 3. Включение дисплея и максимальная яркость (0x8F)
  tmStart();
  tmWriteByte(0x8F);
  tmStop();
}

void displayNumber(long num) {
  uint8_t segs[4] = {SEG_BLANK, SEG_BLANK, SEG_BLANK, SEG_BLANK};
  if (num > 9999) num = 9999;
  if (num < -999) num = -999;

  bool neg = (num < 0);
  unsigned long val = neg ? (unsigned long)(-num) : (unsigned long)num;

  if (val == 0) {
    segs[3] = DIGIT_MAP[0];
  } else {
    int idx = 3;
    while (val > 0 && idx >= 0) {
      segs[idx--] = DIGIT_MAP[val % 10];
      val /= 10;
    }
    if (neg && idx >= 0) {
      segs[idx] = SEG_MINUS;
    }
  }
  displaySegments(segs);
}

void setup() {
  pinMode(PIN_CLK, OUTPUT);
  pinMode(PIN_DIO, OUTPUT);
  Serial.begin(9600);

  displayNumber(0);
  Serial.println("TM1637 готов! Введите число (-999..9999) и нажмите Enter:");
}

void loop() {
  if (Serial.available() > 0) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) {
      long num = s.toInt();
      if (num < -999 || num > 9999) {
        Serial.println("Ошибка: введите число от -999 до 9999.");
      } else {
        displayNumber(num);
        Serial.print("Выведено на TM1637: ");
        Serial.println(num);
      }
    }
  }
}
