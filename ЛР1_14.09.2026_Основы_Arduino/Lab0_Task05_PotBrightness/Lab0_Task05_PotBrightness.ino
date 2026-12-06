#define PIN_LED 9
#define PIN_POT A0

void setup() {
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int potValue = analogRead(PIN_POT);              // 0..1023
  int brightness = map(potValue, 0, 1023, 0, 255); // 0..255 для ШИМ

  analogWrite(PIN_LED, brightness);

  Serial.print("Потенциометр: ");
  Serial.print(potValue);
  Serial.print(" | Яркость (PWM): ");
  Serial.println(brightness);

  delay(200);
}
