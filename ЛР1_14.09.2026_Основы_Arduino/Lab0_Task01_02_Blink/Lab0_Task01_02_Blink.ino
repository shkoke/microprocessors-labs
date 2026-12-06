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
