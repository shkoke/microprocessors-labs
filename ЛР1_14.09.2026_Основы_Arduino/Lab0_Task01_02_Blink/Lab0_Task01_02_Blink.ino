// Лабораторная работа №0 (Задания 1 и 2)
// Мигание встроенным (или внешним на пине 13 через резистор 220 Ом) светодиодом

#define PIN_LED 13

void setup() {
  pinMode(PIN_LED, OUTPUT);
}

void loop() {
  digitalWrite(PIN_LED, HIGH); // Включаем светодиод
  delay(1000);                 // Ждём 1 секунду
  digitalWrite(PIN_LED, LOW);  // Выключаем светодиод
  delay(1000);                 // Ждём 1 секунду
}
