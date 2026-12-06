// Лабораторная работа №0 (Задание 9)
// Светофор на одном RGB-светодиоде
// Жёлтый получается смешением Красного и Зелёного (R=255, G=150, B=0).
// Одновременно зажечь и красный, и жёлтый на одном RGB-светодиоде нельзя.

#define PIN_R 9
#define PIN_G 10
#define PIN_B 11

// Если у тебя RGB-светодиод с ОБЩИМ АНОДОМ (+5V на общей ноге), поменяй false на true
#define COMMON_ANODE false

void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  if (COMMON_ANODE) {
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void setup() {
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);
}

void loop() {
  // Зелёный 4 секунды
  setRGB(0, 255, 0);
  delay(4000);

  // Зелёный мигает 3 секунды
  for (int i = 0; i < 3; i++) {
    setRGB(0, 0, 0);
    delay(500);
    setRGB(0, 255, 0);
    delay(500);
  }

  // Жёлтый (красный + зелёный) 1.5 секунды
  setRGB(255, 150, 0);
  delay(1500);

  // Красный 5 секунд
  setRGB(255, 0, 0);
  delay(5000);
}
