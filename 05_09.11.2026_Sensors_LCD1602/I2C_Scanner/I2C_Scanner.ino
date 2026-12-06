// Вспомогательный скетч: I2C-сканер адресов (для LCD 1602 и OLED SSD1306)
// Подключи экран к A4 (SDA) и A5 (SCL), залей скетч и открой Монитор порта (9600).

#include <Wire.h>

void setup() {
  Wire.begin();
  Serial.begin(9600);
  Serial.println("Scanning I2C bus...");
}

void loop() {
  byte count = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found I2C device at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
      count++;
    }
  }
  if (count == 0) Serial.println("No I2C devices found!");
  else Serial.println("Scan complete.");
  delay(3000);
}
