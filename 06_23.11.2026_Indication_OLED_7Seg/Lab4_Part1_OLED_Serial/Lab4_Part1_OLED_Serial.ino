// Лабораторная работа №4 (Часть 1) — OLED 128x64 (SSD1306 I2C) + ввод строки из Serial
// Подключение:
//   VCC -> 5V (или 3.3V, смотри на плате дисплея)
//   GND -> GND
//   SDA -> A4
//   SCL -> A5

#include <GyverOLED.h>

GyverOLED<SSD1306_128x64, OLED_NO_BUFFER> oled;

void showMessageOnOled(const String &text) {
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("Serial input:");

  if (text.length() <= 10) {
    oled.setScale(2);
    oled.setCursor(0, 3);
    oled.print(text);
  } else {
    oled.setScale(1);
    oled.setCursor(0, 2);
    oled.print(text);
  }
}

void setup() {
  Serial.begin(9600);
  oled.init();
  oled.clear();

  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("OLED SSD1306 Ready");
  oled.setCursor(0, 2);
  oled.print("Enter text in");
  oled.setCursor(0, 3);
  oled.print("Serial Monitor...");

  Serial.println("OLED готов! Введите строку и нажмите Enter (настройте 'Новая строка / NL').");
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim(); // Убираем лишние \r и пробелы по краям

    if (input.length() > 0) {
      showMessageOnOled(input);
      Serial.print("Выведено на OLED: ");
      Serial.println(input);
    }
  }
}
