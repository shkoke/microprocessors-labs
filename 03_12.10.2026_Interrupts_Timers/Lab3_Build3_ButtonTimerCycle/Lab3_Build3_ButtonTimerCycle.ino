// Лабораторная работа №3 (Части 1-2) — Сборка 3: Кнопка + Таймер (цикл 1 Гц 5 раз + пауза 5 с)
// По нажатию кнопки на пине 2:
//  - запускается переменное мигание светодиода на пине 13:
//    5 миганий с частотой 1 Гц (5 сек: 0.5с ВКЛ / 0.5с ВЫКЛ x 5), затем 5 сек ВЫКЛ, цикл повторяется.
//  - в консоль выводится время, прошедшее с предыдущего нажатия кнопки.

#include <avr/io.h>
#include <avr/interrupt.h>

#define PIN_BTN 2
#define PIN_LED 13

volatile bool cycleActive = false;
volatile uint8_t halfSecTick = 0; // 0..9 = мигание (5 раз по 1с), 10..19 = выключен 5 сек

volatile bool pressEvent = false;
volatile bool hasPreviousPress = false;
volatile unsigned long lastPressMs = 0;
volatile unsigned long elapsedMs = 0;
volatile unsigned long lastIsrDebounceMs = 0;

void onButtonISR() {
  unsigned long now = millis();
  if (now - lastIsrDebounceMs < 150UL) return; // Антидребезг
  lastIsrDebounceMs = now;

  if (hasPreviousPress) {
    elapsedMs = now - lastPressMs;
  } else {
    hasPreviousPress = true;
    elapsedMs = 0;
  }
  lastPressMs = now;
  pressEvent = true;

  // Запускаем (или перезапускаем) цикл мигания с нуля
  cycleActive = true;
  halfSecTick = 0;
  TCNT1 = 0;
  digitalWrite(PIN_LED, HIGH);
}

// Timer1 срабатывает каждые 0.5 секунды (2 Гц)
ISR(TIMER1_COMPA_vect) {
  if (!cycleActive) return;

  halfSecTick++;
  if (halfSecTick >= 20) {
    halfSecTick = 0; // Прошло 10 секунд (5с мигания + 5с паузы) -> повторяем цикл
  }

  if (halfSecTick < 10) {
    // Чётный тик (0,2,4,6,8) = ВКЛ, нечётный (1,3,5,7,9) = ВЫКЛ -> ровно 5 миганий с частотой 1 Гц
    digitalWrite(PIN_LED, (halfSecTick % 2 == 0) ? HIGH : LOW);
  } else {
    // Тики 10..19 = 5 секунд светодиод выключен
    digitalWrite(PIN_LED, LOW);
  }
}

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  digitalWrite(PIN_LED, LOW);

  Serial.begin(9600);

  // Настройка Timer1 в режиме CTC на 0.5 секунды:
  // OCR1A = (0.5 с / 0.000064 с) - 1 = 7812.5 - 1 -> 7811
  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 7811;
  TCCR1B |= (1 << WGM12);
  TCCR1B |= (1 << CS12) | (1 << CS10); // Делитель 1024
  TIMSK1 |= (1 << OCIE1A);
  sei();

  attachInterrupt(digitalPinToInterrupt(PIN_BTN), onButtonISR, FALLING);
  Serial.println("Сборка 3 готова. Нажмите кнопку на пине 2 для запуска цикла.");
}

void loop() {
  if (pressEvent) {
    noInterrupts();
    unsigned long dt = elapsedMs;
    bool prev = hasPreviousPress;
    pressEvent = false;
    interrupts();

    if (dt == 0 && prev) {
      Serial.println("Первое нажатие! Цикл запущен (5 миганий 1 Гц -> 5 сек пауза).");
    } else {
      Serial.print("Нажатие! Прошло с прошлого нажатия: ");
      Serial.print(dt);
      Serial.print(" мс (");
      Serial.print(dt / 1000.0, 2);
      Serial.println(" с)");
    }
  }
}
