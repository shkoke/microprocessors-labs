// Лабораторная работа №0 (Задание 7А)
// Светофор на 3 светодиодах на задержках delay()

#define PIN_RED    13
#define PIN_YELLOW 12
#define PIN_GREEN  11

void setup() {
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
}

void loop() {
  // 1. Зелёный горит постоянно 5 секунд
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_GREEN, HIGH);
  delay(5000);

  // 2. Последние 3 секунды зелёный мигает (3 раза по 1 с)
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_GREEN, LOW);
    delay(500);
    digitalWrite(PIN_GREEN, HIGH);
    delay(500);
  }

  // 3. Зелёный гаснет, жёлтый горит 1 секунду
  digitalWrite(PIN_GREEN, LOW);
  digitalWrite(PIN_YELLOW, HIGH);
  delay(1000);

  // 4. Жёлтый гаснет, красный горит 4 секунды
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_RED, HIGH);
  delay(4000);

  // 5. Последняя 1 секунда красного — горят красный + жёлтый вместе
  digitalWrite(PIN_YELLOW, HIGH);
  delay(1000);

  // 6. Оба гаснут и цикл повторяется с зелёного
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
}
