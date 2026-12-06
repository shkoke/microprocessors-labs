// Лабораторная работа №2 — Метод 1: Классический КДА (switch-case)
// Автомобильный светофор с пешеходной кнопкой, аварийным и ночным режимами.
// Полностью неблокирующая логика на millis().

#define PIN_RED       13
#define PIN_YELLOW    12
#define PIN_GREEN     11
#define PIN_BTN       2  // Пешеход / ночной режим (INPUT_PULLUP, нажата = LOW)
#define PIN_EMERGENCY 3  // Вход аварии (INPUT_PULLUP, замыкание на GND = авария)

const unsigned long GREEN_MS      = 10000UL;
const unsigned long YELLOW_MS     = 3000UL;
const unsigned long RED_MS        = 10000UL;
const unsigned long RED_PED_MS    = 15000UL;
const unsigned long BLINK_MS      = 500UL;
const unsigned long DEBOUNCE_MS   = 50UL;
const unsigned long LONG_PRESS_MS = 1500UL;

enum State { S_GREEN, S_YELLOW, S_RED, S_WARNING };

const char* stateName(State s) {
  switch (s) {
    case S_GREEN:   return "S_GREEN";
    case S_YELLOW:  return "S_YELLOW";
    case S_RED:     return "S_RED";
    case S_WARNING: return "S_WARNING";
    default:        return "S_UNKNOWN";
  }
}

State currentState = S_GREEN;
State savedState   = S_GREEN; // Куда вернуться после выхода из S_WARNING

unsigned long stateStart = 0;
unsigned long duration   = 0;
unsigned long lastBlink  = 0;
bool yellowBlinkOn = false;

bool pedRequest       = false;
bool emergencyActive  = false; // Физический пин 3 или Serial-команда 'e'
bool serialEmergency  = false;
bool nightMode        = false;

// Антидребезг кнопки (пин 2)
int btnLastReading    = HIGH;
int btnStableState    = HIGH;
unsigned long btnDebounceMs = 0;
unsigned long btnPressStart = 0;
bool longPressHandled = false;

// Антидребезг пина аварии (пин 3)
int emgLastReading    = HIGH;
int emgStableState    = HIGH;
unsigned long emgDebounceMs = 0;

void setOutputsForState(State s) {
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_GREEN, LOW);

  switch (s) {
    case S_GREEN:  digitalWrite(PIN_GREEN, HIGH);  break;
    case S_YELLOW: digitalWrite(PIN_YELLOW, HIGH); break;
    case S_RED:    digitalWrite(PIN_RED, HIGH);    break;
    case S_WARNING:
      yellowBlinkOn = true;
      lastBlink = millis();
      digitalWrite(PIN_YELLOW, HIGH);
      break;
  }
}

void goToState(State next, unsigned long dur, const char* reason) {
  State prev = currentState;
  currentState = next;
  stateStart = millis();
  duration = dur;
  setOutputsForState(next);

  Serial.print("[");
  Serial.print(stateStart);
  Serial.print(" ms] STATE: ");
  Serial.print(stateName(prev));
  Serial.print(" -> ");
  Serial.print(stateName(next));
  Serial.print(" | Reason: ");
  Serial.println(reason);
}

unsigned long defaultDurationFor(State s) {
  switch (s) {
    case S_GREEN:  return GREEN_MS;
    case S_YELLOW: return YELLOW_MS;
    case S_RED:    return RED_MS;
    default:       return BLINK_MS;
  }
}

void triggerPedRequest(const char* src) {
  if (emergencyActive || nightMode) {
    Serial.println("[LOG] Пешеходный запрос проигнорирован (режим WARNING)");
    return;
  }
  if (!pedRequest) {
    pedRequest = true;
    Serial.print("[");
    Serial.print(millis());
    Serial.print(" ms] EVENT: E_PED_REQ (");
    Serial.print(src);
    Serial.println(")");
  }
}

void toggleNightMode(const char* src) {
  if (emergencyActive) {
    Serial.println("[LOG] Нельзя переключить ночной режим во время аварии!");
    return;
  }
  nightMode = !nightMode;
  Serial.print("[");
  Serial.print(millis());
  Serial.print(" ms] EVENT: E_NIGHT_MODE_TOGGLE -> ");
  Serial.print(nightMode ? "ON" : "OFF");
  Serial.print(" (");
  Serial.print(src);
  Serial.println(")");

  if (nightMode) {
    if (currentState != S_WARNING) savedState = currentState;
    goToState(S_WARNING, BLINK_MS, "Night mode ON");
  } else {
    goToState(savedState, defaultDurationFor(savedState), "Night mode OFF");
  }
}

void updateEmergencyState(bool newEmg, const char* src) {
  if (newEmg == emergencyActive) return;
  emergencyActive = newEmg;

  if (emergencyActive) {
    Serial.print("["); Serial.print(millis());
    Serial.print(" ms] EVENT: E_EMERGENCY_ON ("); Serial.print(src); Serial.println(")");
    if (currentState != S_WARNING) savedState = currentState;
    goToState(S_WARNING, BLINK_MS, "Emergency ON");
  } else {
    Serial.print("["); Serial.print(millis());
    Serial.print(" ms] EVENT: E_EMERGENCY_OFF ("); Serial.print(src); Serial.println(")");
    if (nightMode) {
      goToState(S_WARNING, BLINK_MS, "Emergency OFF -> Night mode active");
    } else {
      goToState(savedState, defaultDurationFor(savedState), "Emergency OFF -> Resume");
    }
  }
}

void readInputs() {
  unsigned long now = millis();

  // 1. Кнопка (пин 2): короткое нажатие = пешеход, длинное >= 1.5с = ночной режим
  int bRead = digitalRead(PIN_BTN);
  if (bRead != btnLastReading) {
    btnDebounceMs = now;
    btnLastReading = bRead;
  }
  if ((now - btnDebounceMs) >= DEBOUNCE_MS) {
    if (bRead != btnStableState) {
      btnStableState = bRead;
      if (btnStableState == LOW) {
        btnPressStart = now;
        longPressHandled = false;
      } else {
        if (!longPressHandled) {
          triggerPedRequest("Button");
        }
      }
    }
    if (btnStableState == LOW && !longPressHandled && (now - btnPressStart >= LONG_PRESS_MS)) {
      longPressHandled = true;
      toggleNightMode("Long press");
    }
  }

  // 2. Аппаратный пин аварии (пин 3)
  int eRead = digitalRead(PIN_EMERGENCY);
  if (eRead != emgLastReading) {
    emgDebounceMs = now;
    emgLastReading = eRead;
  }
  if ((now - emgDebounceMs) >= DEBOUNCE_MS) {
    emgStableState = eRead;
  }

  // 3. Команды из Serial для удобной проверки (p, e, n)
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 'p' || c == 'P') triggerPedRequest("Serial");
    else if (c == 'n' || c == 'N') toggleNightMode("Serial");
    else if (c == 'e' || c == 'E') serialEmergency = !serialEmergency;
  }

  bool combinedEmg = (emgStableState == LOW) || serialEmergency;
  updateEmergencyState(combinedEmg, serialEmergency ? "Serial/Pin" : "Pin3");
}

void setup() {
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_EMERGENCY, INPUT_PULLUP);

  Serial.begin(115200);
  Serial.println("=== Lab 2 Method 1: Switch-Case FSM ===");
  Serial.println("Serial commands: 'p' = Ped, 'e' = Emergency toggle, 'n' = Night toggle");
  goToState(S_GREEN, GREEN_MS, "Init");
}

void loop() {
  readInputs();
  unsigned long now = millis();

  switch (currentState) {
    case S_GREEN:
      if (now - stateStart >= duration) {
        goToState(S_YELLOW, YELLOW_MS, pedRequest ? "Timer + Ped pending" : "Timer");
      }
      break;

    case S_YELLOW:
      if (now - stateStart >= duration) {
        if (pedRequest) {
          pedRequest = false;
          goToState(S_RED, RED_PED_MS, "Timer + Ped extended (+5s)");
        } else {
          goToState(S_RED, RED_MS, "Timer");
        }
      }
      break;

    case S_RED:
      if (now - stateStart >= duration) {
        goToState(S_GREEN, GREEN_MS, "Timer");
      }
      break;

    case S_WARNING:
      if (now - lastBlink >= BLINK_MS) {
        lastBlink = now;
        yellowBlinkOn = !yellowBlinkOn;
        digitalWrite(PIN_YELLOW, yellowBlinkOn ? HIGH : LOW);
      }
      break;

    default:
      // Нештатное состояние -> безопасный режим
      goToState(S_WARNING, BLINK_MS, "Fault fallback");
      break;
  }
}
