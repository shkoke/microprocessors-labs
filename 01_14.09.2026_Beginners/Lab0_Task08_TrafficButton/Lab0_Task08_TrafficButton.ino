// Лабораторная работа №0 (Задание 8)
// Светофор по кнопке: всегда горит зелёный; после нажатия кнопки через 5 секунд
// запускается цикл переключения и затем снова ожидание нажатия.

#define PIN_RED    13
#define PIN_YELLOW 12
#define PIN_GREEN  11
#define PIN_BTN    2

void setup() {
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  Serial.begin(9600);

  digitalWrite(PIN_GREEN, HIGH);
  Serial.println("Горит зелёный. Нажмите кнопку для переключения.");
}

void loop() {
  // Ждём нажатия кнопки
  if (digitalRead(PIN_BTN) == LOW) {
    delay(50); // Простой антидребезг
    if (digitalRead(PIN_BTN) == LOW) {
      Serial.println("Кнопка нажата! Ожидание 5 секунд...");
      delay(5000);

      // Мигание зелёным 3 секунды
      for (int i = 0; i < 3; i++) {
        digitalWrite(PIN_GREEN, LOW);
        delay(500);
        digitalWrite(PIN_GREEN, HIGH);
        delay(500);
      }

      // Жёлтый 1 секунда
      digitalWrite(PIN_GREEN, LOW);
      digitalWrite(PIN_YELLOW, HIGH);
      delay(1000);

      // Красный 4 секунды + 1 секунда с жёлтым
      digitalWrite(PIN_YELLOW, LOW);
      digitalWrite(PIN_RED, HIGH);
      delay(4000);
      digitalWrite(PIN_YELLOW, HIGH);
      delay(1000);

      // Возврат на зелёный
      digitalWrite(PIN_RED, LOW);
      digitalWrite(PIN_YELLOW, LOW);
      digitalWrite(PIN_GREEN, HIGH);
      Serial.println("Цикл завершён. Горит зелёный, ждём следующее нажатие.");
    }
  }
}
