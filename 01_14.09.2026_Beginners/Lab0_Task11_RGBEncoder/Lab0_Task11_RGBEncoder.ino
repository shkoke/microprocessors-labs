// Лабораторная работа №0 (Задание 11*)
// RGB-светодиод + энкодер:
// - Вращение без нажатия меняет оттенок (цвет H: 0..359)
// - Вращение при зажатой кнопке энкодера меняет яркость V (0..255) текущего цвета

#define PIN_R   9
#define PIN_G   10
#define PIN_B   11
#define ENC_CLK 2
#define ENC_DT  3
#define ENC_SW  4

#define COMMON_ANODE false

int hue = 0;
int brightness = 255;
int lastClkState;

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

void hsvToRgb(int h, uint8_t val, uint8_t &r, uint8_t &g, uint8_t &b) {
  h = ((h % 360) + 360) % 360;
  int region = h / 60;
  int rem = h % 60;
  uint8_t up = (uint32_t)val * rem / 60;
  uint8_t down = (uint32_t)val * (60 - rem) / 60;

  switch (region) {
    case 0: r = val;  g = up;   b = 0;    break;
    case 1: r = down; g = val;  b = 0;    break;
    case 2: r = 0;    g = val;  b = up;   break;
    case 3: r = 0;    g = down; b = val;  break;
    case 4: r = up;   g = 0;    b = val;  break;
    default:r = val;  g = 0;    b = down; break;
  }
}

void updateColor() {
  uint8_t r, g, b;
  hsvToRgb(hue, (uint8_t)brightness, r, g, b);
  setRGB(r, g, b);
}

void setup() {
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);
  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT,  INPUT_PULLUP);
  pinMode(ENC_SW,  INPUT_PULLUP);

  Serial.begin(9600);
  lastClkState = digitalRead(ENC_CLK);
  updateColor();
}

void loop() {
  int clkState = digitalRead(ENC_CLK);
  if (clkState != lastClkState && clkState == LOW) {
    int dir = (digitalRead(ENC_DT) != clkState) ? 1 : -1;
    bool btnHeld = (digitalRead(ENC_SW) == LOW);

    if (btnHeld) {
      // Удерживаем кнопку -> крутим яркость
      brightness = constrain(brightness + dir * 15, 0, 255);
      Serial.print("Яркость: ");
      Serial.println(brightness);
    } else {
      // Кнопка отпущена -> крутим цвет
      hue = (hue + dir * 10 + 360) % 360;
      Serial.print("Оттенок H: ");
      Serial.println(hue);
    }
    updateColor();
  }
  lastClkState = clkState;
}
