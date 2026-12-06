// Лабораторная работа №0 (Задание 3)
// Светодиод горит только пока зажата кнопка + вывод состояния кнопки в Serial

#define PIN_LED 13
#define PIN_BTN 2 // Кнопка подключена между пином 2 и GND

bool lastPressed = false;
unsigned long lastPrintMs = 0;

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP); // Внутренняя подтяжка: отпущена = HIGH, нажата = LOW
  Serial.begin(9600);

  lastPressed = (digitalRead(PIN_BTN) == LOW);
  digitalWrite(PIN_LED, lastPressed ? HIGH : LOW);
  Serial.println(lastPressed ? "Кнопка нажата" : "Кнопка отпущена");
}

void loop() {
  bool isPressed = (digitalRead(PIN_BTN) == LOW);
  digitalWrite(PIN_LED, isPressed ? HIGH : LOW);

  unsigned long now = millis();
  // Печатаем сразу при изменении или раз в 500 мс, чтобы не забивать порт
  if (isPressed != lastPressed || (now - lastPrintMs >= 500)) {
    lastPressed = isPressed;
    lastPrintMs = now;
    Serial.println(isPressed ? "Кнопка нажата" : "Кнопка отпущена");
  }
  delay(20);
}
