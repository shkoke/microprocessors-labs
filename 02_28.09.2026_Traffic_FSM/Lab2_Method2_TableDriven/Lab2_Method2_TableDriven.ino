// Лабораторная работа №2 — Метод 2: Табличный КДА (table-driven FSM)
// Двумерная таблица обработчиков fsmTable[NUM_STATES][NUM_EVENTS] + кольцевая очередь событий.

#define PIN_RED       13
#define PIN_YELLOW    12
#define PIN_GREEN     11
#define PIN_BTN       2
#define PIN_EMERGENCY 3

const unsigned long GREEN_MS      = 10000UL;
const unsigned long YELLOW_MS     = 3000UL;
const unsigned long RED_MS        = 10000UL;
const unsigned long RED_PED_MS    = 15000UL;
const unsigned long BLINK_MS      = 500UL;
const unsigned long DEBOUNCE_MS   = 50UL;
const unsigned long LONG_PRESS_MS = 1500UL;

enum State { S_GREEN = 0, S_YELLOW, S_RED, S_WARNING, NUM_STATES };
enum Event {
  E_NONE = 0,
  E_TIMER_EXPIRE,
  E_PED_REQ,
  E_EMERGENCY_ON,
  E_EMERGENCY_OFF,
  E_NIGHT_MODE_TOGGLE,
  NUM_EVENTS
};

typedef void (*Handler)(void);

const char* stateName(State s) {
  switch (s) {
    case S_GREEN:   return "S_GREEN";
    case S_YELLOW:  return "S_YELLOW";
    case S_RED:     return "S_RED";
    case S_WARNING: return "S_WARNING";
    default:        return "S_UNKNOWN";
  }
}

const char* eventName(Event e) {
  switch (e) {
    case E_TIMER_EXPIRE:      return "E_TIMER_EXPIRE";
    case E_PED_REQ:           return "E_PED_REQ";
    case E_EMERGENCY_ON:      return "E_EMERGENCY_ON";
    case E_EMERGENCY_OFF:     return "E_EMERGENCY_OFF";
    case E_NIGHT_MODE_TOGGLE: return "E_NIGHT_MODE_TOGGLE";
    default:                  return "E_NONE";
  }
}

// Кольцевая очередь событий (Ring Buffer)
const uint8_t QUEUE_CAP = 8;
Event eventQueue[QUEUE_CAP];
uint8_t qHead = 0, qTail = 0, qCount = 0;

bool pushEvent(Event ev) {
  if (ev == E_NONE || qCount >= QUEUE_CAP) return false;
  eventQueue[qTail] = ev;
  qTail = (qTail + 1) % QUEUE_CAP;
  qCount++;
  return true;
}

Event popEvent() {
  if (qCount == 0) return E_NONE;
  Event ev = eventQueue[qHead];
  qHead = (qHead + 1) % QUEUE_CAP;
  qCount--;
  return ev;
}

State currentState = S_GREEN;
State savedState   = S_GREEN;

unsigned long stateStart = 0;
unsigned long stateDur   = 0;
bool yellowBlinkOn = false;

bool pedRequest      = false;
bool emergencyActive = false;
bool serialEmergency = false;
bool nightMode       = false;

// Антидребезг кнопки и пина аварии
int btnLastReading = HIGH, btnStableState = HIGH;
unsigned long btnDebounceMs = 0, btnPressStart = 0;
bool longPressHandled = false;

int emgLastReading = HIGH, emgStableState = HIGH;
unsigned long emgDebounceMs = 0;
bool lastCombinedEmg = false;

Handler fsmTable[NUM_STATES][NUM_EVENTS];

void setOutputsForState(State s) {
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_GREEN, LOW);

  switch (s) {
    case S_GREEN:   digitalWrite(PIN_GREEN, HIGH);  break;
    case S_YELLOW:  digitalWrite(PIN_YELLOW, HIGH); break;
    case S_RED:     digitalWrite(PIN_RED, HIGH);    break;
    case S_WARNING:
      yellowBlinkOn = true;
      digitalWrite(PIN_YELLOW, HIGH);
      break;
    default: break;
  }
}

void transitionTo(State next, unsigned long dur, const char* reason) {
  State prev = currentState;
  currentState = next;
  stateStart = millis();
  stateDur = dur;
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

// --- Обработчики ячеек таблицы ---
void onGreenTimer() {
  transitionTo(S_YELLOW, YELLOW_MS, pedRequest ? "Timer + Ped pending" : "Timer");
}

void onYellowTimer() {
  if (pedRequest) {
    pedRequest = false;
    transitionTo(S_RED, RED_PED_MS, "Timer + Ped extended (+5s)");
  } else {
    transitionTo(S_RED, RED_MS, "Timer");
  }
}

void onRedTimer() {
  transitionTo(S_GREEN, GREEN_MS, "Timer");
}

void onWarningTimer() {
  stateStart = millis();
  yellowBlinkOn = !yellowBlinkOn;
  digitalWrite(PIN_YELLOW, yellowBlinkOn ? HIGH : LOW);
}

void onNormalPedReq() {
  pedRequest = true;
  Serial.print("["); Serial.print(millis());
  Serial.println(" ms] PED_FLAG = true");
}

void onAnyEmergencyOn() {
  emergencyActive = true;
  if (currentState != S_WARNING) savedState = currentState;
  transitionTo(S_WARNING, BLINK_MS, "Emergency ON");
}

void onWarningEmergencyOff() {
  emergencyActive = false;
  if (nightMode) {
    transitionTo(S_WARNING, BLINK_MS, "Emergency OFF -> Night mode active");
  } else {
    transitionTo(savedState, defaultDurationFor(savedState), "Emergency OFF -> Resume");
  }
}

void onNormalNightToggle() {
  nightMode = true;
  savedState = currentState;
  transitionTo(S_WARNING, BLINK_MS, "Night mode ON");
}

void onWarningNightToggle() {
  if (emergencyActive) {
    Serial.println("[LOG] Нельзя выключить WARNING пока активна авария!");
    return;
  }
  nightMode = !nightMode;
  if (!nightMode) {
    transitionTo(savedState, defaultDurationFor(savedState), "Night mode OFF");
  }
}

void setupTable() {
  for (int s = 0; s < NUM_STATES; ++s) {
    for (int e = 0; e < NUM_EVENTS; ++e) {
      fsmTable[s][e] = NULL;
    }
  }

  fsmTable[S_GREEN][E_TIMER_EXPIRE]  = onGreenTimer;
  fsmTable[S_YELLOW][E_TIMER_EXPIRE] = onYellowTimer;
  fsmTable[S_RED][E_TIMER_EXPIRE]    = onRedTimer;
  fsmTable[S_WARNING][E_TIMER_EXPIRE]= onWarningTimer;

  fsmTable[S_GREEN][E_PED_REQ]  = onNormalPedReq;
  fsmTable[S_YELLOW][E_PED_REQ] = onNormalPedReq;
  fsmTable[S_RED][E_PED_REQ]    = onNormalPedReq;

  for (int s = 0; s < NUM_STATES; ++s) {
    fsmTable[s][E_EMERGENCY_ON] = onAnyEmergencyOn;
  }
  fsmTable[S_WARNING][E_EMERGENCY_OFF] = onWarningEmergencyOff;

  fsmTable[S_GREEN][E_NIGHT_MODE_TOGGLE]   = onNormalNightToggle;
  fsmTable[S_YELLOW][E_NIGHT_MODE_TOGGLE]  = onNormalNightToggle;
  fsmTable[S_RED][E_NIGHT_MODE_TOGGLE]     = onNormalNightToggle;
  fsmTable[S_WARNING][E_NIGHT_MODE_TOGGLE] = onWarningNightToggle;
}

void pollInputsAndTimers() {
  unsigned long now = millis();

  // Таймер текущего состояния
  if (now - stateStart >= stateDur) {
    pushEvent(E_TIMER_EXPIRE);
  }

  // Кнопка (пин 2)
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
      } else if (!longPressHandled) {
        pushEvent(E_PED_REQ);
      }
    }
    if (btnStableState == LOW && !longPressHandled && (now - btnPressStart >= LONG_PRESS_MS)) {
      longPressHandled = true;
      pushEvent(E_NIGHT_MODE_TOGGLE);
    }
  }

  // Пин аварии (пин 3)
  int eRead = digitalRead(PIN_EMERGENCY);
  if (eRead != emgLastReading) {
    emgDebounceMs = now;
    emgLastReading = eRead;
  }
  if ((now - emgDebounceMs) >= DEBOUNCE_MS) {
    emgStableState = eRead;
  }

  // Serial-команды
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 'p' || c == 'P') pushEvent(E_PED_REQ);
    else if (c == 'n' || c == 'N') pushEvent(E_NIGHT_MODE_TOGGLE);
    else if (c == 'e' || c == 'E') serialEmergency = !serialEmergency;
  }

  bool combinedEmg = (emgStableState == LOW) || serialEmergency;
  if (combinedEmg != lastCombinedEmg) {
    lastCombinedEmg = combinedEmg;
    pushEvent(combinedEmg ? E_EMERGENCY_ON : E_EMERGENCY_OFF);
  }
}

void setup() {
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_EMERGENCY, INPUT_PULLUP);

  Serial.begin(115200);
  setupTable();

  Serial.println("=== Lab 2 Method 2: Table-Driven FSM ===");
  Serial.println("Serial commands: 'p' = Ped, 'e' = Emergency toggle, 'n' = Night toggle");
  transitionTo(S_GREEN, GREEN_MS, "Init");
}

void loop() {
  pollInputsAndTimers();

  Event ev;
  while ((ev = popEvent()) != E_NONE) {
    if (currentState < 0 || currentState >= NUM_STATES) {
      transitionTo(S_WARNING, BLINK_MS, "Invalid state fallback");
      continue;
    }
    if (ev != E_TIMER_EXPIRE) {
      Serial.print("["); Serial.print(millis());
      Serial.print(" ms] EVENT: "); Serial.println(eventName(ev));
    }
    Handler h = fsmTable[currentState][ev];
    if (h != NULL) {
      h();
    }
  }
}
