// Лабораторная работа №0 (Задание 6)
// Потенциометр управляет яркостью (пин 9 ~PWM), но при удержании кнопки (пин 2)
// яркость фиксируется на значении до нажатия и в консоль пишется предупреждение.

#define PIN_LED 9
#define PIN_POT A0
#define PIN_BTN 2

int currentBrightness = 0;

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP); // Нажата = LOW
  Serial.begin(9600);
}

void loop() {
  bool isLocked = (digitalRead(PIN_BTN) == LOW);
  int potValue = analogRead(PIN_POT);

  if (isLocked) {
    // Яркость остаётся зафиксированной (currentBrightness не меняем)
    analogWrite(PIN_LED, currentBrightness);
    Serial.println("Изменение яркости невозможно!");
  } else {
    currentBrightness = map(potValue, 0, 1023, 0, 255);
    analogWrite(PIN_LED, currentBrightness);

    Serial.print("Потенциометр: ");
    Serial.print(potValue);
    Serial.print(" | Яркость: ");
    Serial.println(currentBrightness);
  }

  delay(200);
}
