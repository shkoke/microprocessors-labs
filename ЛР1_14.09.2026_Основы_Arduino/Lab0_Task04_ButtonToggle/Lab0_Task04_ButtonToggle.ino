// Лабораторная работа №0 (Задание 4)
// Переключение светодиода по нажатию кнопки (триггер с антидребезгом) + вывод в Serial

#define PIN_LED 13
#define PIN_BTN 2

bool ledState = false;
int lastReading = HIGH;
int stableState = HIGH;
unsigned long lastDebounceMs = 0;
const unsigned long DEBOUNCE_MS = 50;

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP); // Отпущена = HIGH, нажата = LOW
  Serial.begin(9600);

  digitalWrite(PIN_LED, LOW);
  Serial.println("Светодиод ПОГАШЕН");
}

void loop() {
  int reading = digitalRead(PIN_BTN);

  if (reading != lastReading) {
    lastDebounceMs = millis();
    lastReading = reading;
  }

  if ((millis() - lastDebounceMs) >= DEBOUNCE_MS) {
    if (reading != stableState) {
      stableState = reading;
      // Реагируем только на момент нажатия (переход в LOW)
      if (stableState == LOW) {
        ledState = !ledState;
        digitalWrite(PIN_LED, ledState ? HIGH : LOW);
        Serial.println(ledState ? "Светодиод ГОРИТ" : "Светодиод ПОГАШЕН");
      }
    }
  }
}
