// Лабораторная работа №0 (Задание 7Б)
// Светофор через циклы for с обратным отсчётом секунд зелёного и красного в Serial

#define PIN_RED    13
#define PIN_YELLOW 12
#define PIN_GREEN  11

const int GREEN_TOTAL_SEC = 8; // 5 сек горит + 3 сек мигает
const int RED_TOTAL_SEC   = 5; // 4 сек красный + 1 сек красный+жёлтый

void setup() {
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  // --- ЗЕЛЁНЫЙ (8 -> 1 сек) ---
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
  for (int sec = GREEN_TOTAL_SEC; sec >= 1; sec--) {
    Serial.print("Зелёный, осталось сек: ");
    Serial.println(sec);

    if (sec <= 3) {
      // Последние 3 секунды моргаем
      digitalWrite(PIN_GREEN, LOW);
      delay(500);
      digitalWrite(PIN_GREEN, HIGH);
      delay(500);
    } else {
      digitalWrite(PIN_GREEN, HIGH);
      delay(1000);
    }
  }

  // --- ЖЁЛТЫЙ (1 сек) ---
  digitalWrite(PIN_GREEN, LOW);
  digitalWrite(PIN_YELLOW, HIGH);
  Serial.println("Жёлтый: 1 сек");
  delay(1000);

  // --- КРАСНЫЙ (5 -> 1 сек) ---
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_RED, HIGH);
  for (int sec = RED_TOTAL_SEC; sec >= 1; sec--) {
    Serial.print("Красный, осталось сек: ");
    Serial.println(sec);

    if (sec == 1) {
      // На последней секунде добавляем жёлтый
      digitalWrite(PIN_YELLOW, HIGH);
    }
    delay(1000);
  }

  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
}
