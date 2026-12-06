// Лабораторная работа №3 (Части 1-2) — Сборка 2: Аппаратный таймер Timer1 (CTC)
// Внутреннее прерывание раз в 1 секунду переключает светодиод на пине 13
// без использования delay() и без участия loop().

#include <avr/io.h>
#include <avr/interrupt.h>

#define PIN_LED 13

ISR(TIMER1_COMPA_vect) {
  digitalWrite(PIN_LED, !digitalRead(PIN_LED));
}

void setup() {
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);

  // Настройка Timer1 в режиме CTC на период 1 секунда:
  // Частота Arduino Uno = 16 МГц, делитель = 1024 -> тик = 64 мкс
  // OCR1A = (1.0 с / 0.000064 с) - 1 = 15625 - 1 = 15624
  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 15624;
  TCCR1B |= (1 << WGM12);              // Режим CTC
  TCCR1B |= (1 << CS12) | (1 << CS10); // Делитель 1024
  TIMSK1 |= (1 << OCIE1A);             // Разрешить прерывание по совпадению A
  sei();

  Serial.println("Сборка 2 готова: Timer1 мигает светодиодом (пин 13) с интервалом 1 сек.");
}

void loop() {
  // Основной цикл свободен, мигание полностью идёт в аппаратном прерывании таймера
}
