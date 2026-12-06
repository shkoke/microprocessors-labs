// Лабораторная работа: Работа с DHT11 + HC-SR04 + LCD 1602 (I2C)
//
// Подключение:
//   DHT11:   OUT -> D2, VCC -> 5V, GND -> GND
//   HC-SR04: TRIG -> D12, ECHO -> D11, VCC -> 5V, GND -> GND
//   LCD1602: SDA -> A4, SCL -> A5, VCC -> 5V, GND -> GND

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

#define PIN_DHT  2
#define DHTTYPE  DHT11 // Если у тебя датчик DHT22 — поменяй на DHT22

#define PIN_TRIG 12
#define PIN_ECHO 11

// Если текст не отображается — попробуй заменить 0x27 на 0x3F (или запусти I2C_Scanner)
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(PIN_DHT, DHTTYPE);

unsigned long lastDhtMs  = 0;
unsigned long lastPingMs = 0;

float tempC = NAN;
float humPct = NAN;
long distCm = -1;

long measureDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Таймаут 30 мс (~5 метров), чтобы не зависать при отсутствии эха
  unsigned long duration = pulseIn(PIN_ECHO, HIGH, 30000UL);
  if (duration == 0) return -1;
  long cm = (long)((duration / 2.0) / 29.1);
  if (cm < 2 || cm > 400) return -1;
  return cm;
}

void printLcdLine0() {
  char buf[17];
  if (isnan(tempC) || isnan(humPct)) {
    snprintf(buf, sizeof(buf), "DHT11 Error!    ");
  } else {
    int tInt = (int)tempC;
    int tDec = abs((int)(tempC * 10) % 10);
    int hInt = (int)humPct;
    snprintf(buf, sizeof(buf), "T:%2d.%1dC  H:%3d%% ", tInt, tDec, hInt);
  }
  lcd.setCursor(0, 0);
  lcd.print(buf);
}

void printLcdLine1() {
  char buf[17];
  if (distCm < 0) {
    snprintf(buf, sizeof(buf), "Dist: OutOfRange");
  } else {
    snprintf(buf, sizeof(buf), "Dist: %3ld cm    ", distCm);
  }
  lcd.setCursor(0, 1);
  lcd.print(buf);
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  dht.begin();
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Sensors starting");
  lcd.setCursor(0, 1);
  lcd.print("Please wait...  ");
}

void loop() {
  unsigned long now = millis();

  // Опрос HC-SR04 каждые 300 мс
  if (now - lastPingMs >= 300UL) {
    lastPingMs = now;
    distCm = measureDistanceCm();
    printLcdLine1();

    Serial.print("Расстояние: ");
    if (distCm < 0) Serial.print("вне диапазона");
    else { Serial.print(distCm); Serial.print(" см"); }
    Serial.print(" | T=");
    Serial.print(tempC);
    Serial.print(" C, H=");
    Serial.print(humPct);
    Serial.println(" %");
  }

  // Опрос DHT11 каждые 2000 мс (по даташиту чаще 1-2 сек опрашивать нельзя)
  if (now - lastDhtMs >= 2000UL) {
    lastDhtMs = now;
    humPct = dht.readHumidity();
    tempC = dht.readTemperature();
    printLcdLine0();
  }
}
