// Лабораторная работа №3 (Части 1-2) — Сборка 1: Внешнее прерывание по кнопке
// Кнопка на пине 2 (INT0, INPUT_PULLUP) с антидребезгом 150 мс переключает светодиод на пине 13.

#define PIN_BTN 2
#define PIN_LED 13

volatile bool ledState = false;
volatile bool eventFlag = false;
volatile unsigned long pressCount = 0;
volatile unsigned long lastIsrMs = 0;

void onButtonISR() {
  unsigned long now = millis();
  if (now - lastIsrMs >= 150UL) { // Программный антидребезг
    lastIsrMs = now;
    ledState = !ledState;
    digitalWrite(PIN_LED, ledState ? HIGH : LOW);
    pressCount++;
    eventFlag = true;
  }
}

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  digitalWrite(PIN_LED, LOW);

  Serial.begin(9600);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN), onButtonISR, FALLING);
  Serial.println("Сборка 1 готова. Нажмите кнопку на пине 2.");
}

void loop() {
  if (eventFlag) {
    noInterrupts();
    bool stateCopy = ledState;
    unsigned long countCopy = pressCount;
    eventFlag = false;
    interrupts();

    Serial.print("Прерывание #");
    Serial.print(countCopy);
    Serial.print(" -> Светодиод: ");
    Serial.println(stateCopy ? "ВКЛ" : "ВЫКЛ");
  }
}
