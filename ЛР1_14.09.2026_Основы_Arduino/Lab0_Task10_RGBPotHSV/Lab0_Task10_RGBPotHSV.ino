// Лабораторная работа №0 (Задание 10)
// Плавная смена цветов RGB-светодиода потенциометром по диаграмме HSV (Рис. 1)

#define PIN_R   9
#define PIN_G   10
#define PIN_B   11
#define PIN_POT A0

// Если RGB-светодиод с ОБЩИМ АНОДОМ (+5V), поставь true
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

// Преобразование оттенка H (0..359) и яркости V (0..255) при S=100% по диаграмме
void hsvToRgb(int hue, uint8_t val, uint8_t &r, uint8_t &g, uint8_t &b) {
  hue = ((hue % 360) + 360) % 360;
  int region = hue / 60;          // Сектор 0..5 (каждый по 60 градусов)
  int rem = hue % 60;             // Позиция внутри сектора 0..59
  uint8_t up = (uint32_t)val * rem / 60;
  uint8_t down = (uint32_t)val * (60 - rem) / 60;

  switch (region) {
    case 0: r = val;  g = up;   b = 0;    break; // 0..60°:   Красный -> Жёлтый
    case 1: r = down; g = val;  b = 0;    break; // 60..120°: Жёлтый -> Зелёный
    case 2: r = 0;    g = val;  b = up;   break; // 120..180°: Зелёный -> Голубой
    case 3: r = 0;    g = down; b = val;  break; // 180..240°: Голубой -> Синий
    case 4: r = up;   g = 0;    b = val;  break; // 240..300°: Синий -> Пурпурный
    default:r = val;  g = 0;    b = down; break; // 300..360°: Пурпурный -> Красный
  }
}

void setup() {
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int pot = analogRead(PIN_POT);
  int hue = map(pot, 0, 1023, 0, 359);

  uint8_t r, g, b;
  hsvToRgb(hue, 255, r, g, b);
  setRGB(r, g, b);

  Serial.print("H="); Serial.print(hue);
  Serial.print("° -> R="); Serial.print(r);
  Serial.print(" G="); Serial.print(g);
  Serial.print(" B="); Serial.println(b);

  delay(100);
}
