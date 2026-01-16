// =======================================================
// =================== PIN SETUP =========================
// =======================================================

#define PIN_RED    11
#define PIN_BLUE   9
#define PIN_GREEN  5
#define PIN_WHITE  10

enum LightIndex {
  RED = 0,
  BLUE,
  GREEN,
  WHITE
};

const int lights[] = {
  PIN_RED,    // RED
  PIN_BLUE,   // BLUE
  PIN_GREEN,  // GREEN
  PIN_WHITE   // WHITE
};

const int NUM_LIGHTS = 4;

// =======================================================
// ================= GLOBAL STATE ========================
// =======================================================

int BPM = 92;
int beatDelay;
bool stopEffect = false;

// =======================================================
// ================= FUNCTION PROTOTYPES =================
// =======================================================

void strobeAll();
void bounceAll();
void chase();
void randomChaos();
void wave();
void blinkAlternate();
void randomFade();
void whiteStrobe();

void turnAll(int state);
void turnOne(int index);
void setLightByIndex(int index, int state);
int  getLightIndexByName(String name);
void handleMultiLightCommand(String command);
void runPreset(struct Preset p);

// =======================================================
// =================== ENUMS ==============================
// =======================================================

enum LightCommand {
  CMD_STROBE = 1,
  CMD_BOUNCE,
  CMD_CHASE,
  CMD_CHAOS,
  CMD_WAVE,
  CMD_BLINK_ALT,
  CMD_RANDOM_FADE,
  CMD_WHITE_STROBE,
  CMD_ALL_ON,
  CMD_ALL_OFF
};

// =======================================================
// =================== PRESETS ============================
// =======================================================

struct Preset {
  String name;
  int sequence[4];
  int length;
};

Preset presets[] = {
  {"Party Mode",  {CMD_STROBE, CMD_BOUNCE, CMD_CHAOS, CMD_WHITE_STROBE}, 4},
  {"Chill Mode",  {CMD_WAVE, CMD_BLINK_ALT, CMD_RANDOM_FADE, CMD_ALL_OFF}, 4},
  {"Knight Rider",{CMD_BOUNCE, CMD_CHASE, CMD_ALL_OFF}, 3}
};

// =======================================================
// ================= EFFECT POINTERS =====================
// =======================================================

typedef void (*EffectFunction)();
EffectFunction effects[] = {
  strobeAll,
  bounceAll,
  chase,
  randomChaos,
  wave,
  blinkAlternate,
  randomFade,
  whiteStrobe
};

const int NUM_EFFECTS = sizeof(effects) / sizeof(effects[0]);

// =======================================================
// ===================== SETUP ============================
// =======================================================

void setup() {
  Serial.begin(9600);

  for (int i = 0; i < NUM_LIGHTS; i++)
    pinMode(lights[i], OUTPUT);

  beatDelay = 60000 / BPM;
  randomSeed(analogRead(0));

  Serial.println("================================");
  Serial.println(" LED CONTROLLER READY ");
  Serial.println("================================");
  Serial.println("Commands:");
  Serial.println(" red blue green white on/off");
  Serial.println(" all on / all off");
  Serial.println(" 1-8 effects");
  Serial.println(" bpm:#");
  Serial.println(" preset:#");
}

// =======================================================
// ====================== LOOP ============================
// =======================================================

void loop() {
  if (Serial.available() == 0) return;

  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toLowerCase();

  // ---------- Global ON / OFF ----------
  if (command == "all on" || command == "on") {
    stopEffect = true;
    turnAll(HIGH);
    Serial.println("All lights ON");
    return;
  }

  if (command == "all off" || command == "off") {
    stopEffect = true;
    turnAll(LOW);
    Serial.println("All lights OFF");
    return;
  }

  // ---------- Multi-Light Commands ----------
  if (command.endsWith(" on") || command.endsWith(" off")) {
    handleMultiLightCommand(command);
    return;
  }

  stopEffect = false;

  // ---------- BPM ----------
  if (command.startsWith("bpm:")) {
    BPM = command.substring(4).toInt();
    if (BPM <= 0) BPM = 60;
    beatDelay = 60000 / BPM;
    Serial.println("BPM set to " + String(BPM));
    return;
  }

  // ---------- Presets ----------
  if (command.startsWith("preset:")) {
    int index = command.substring(7).toInt();
    if (index >= 0 && index < sizeof(presets) / sizeof(presets[0])) {
      runPreset(presets[index]);
    } else {
      Serial.println("Invalid preset index");
    }
    return;
  }

  // ---------- Effects ----------
  int cmd = command.toInt();
  if (cmd >= 1 && cmd <= NUM_EFFECTS) {
    effects[cmd - 1]();
    return;
  }

  Serial.println("Unknown command");
}

// =======================================================
// ===================== HELPERS ==========================
// =======================================================

void turnAll(int state) {
  for (int i = 0; i < NUM_LIGHTS; i++)
    digitalWrite(lights[i], state);
}

void turnOne(int index) {
  turnAll(LOW);
  setLightByIndex(index, HIGH);
}

void setLightByIndex(int index, int state) {
  if (index < 0 || index >= NUM_LIGHTS) return;
  digitalWrite(lights[index], state);
}

int getLightIndexByName(String name) {
  if (name == "red")   return RED;
  if (name == "blue")  return BLUE;
  if (name == "green") return GREEN;
  if (name == "white") return WHITE;
  return -1;
}

// =======================================================
// ============ MULTI-LIGHT PARSER =======================
// =======================================================

void handleMultiLightCommand(String command) {
  stopEffect = true;

  bool state = command.endsWith(" on");
  command.replace(" on", "");
  command.replace(" off", "");

  int start = 0;
  while (true) {
    int space = command.indexOf(' ', start);
    String token = (space == -1)
                   ? command.substring(start)
                   : command.substring(start, space);

    int index = getLightIndexByName(token);
    if (index != -1) {
      setLightByIndex(index, state ? HIGH : LOW);
      Serial.println(token + String(state ? " ON" : " OFF"));
    }

    if (space == -1) break;
    start = space + 1;
  }
}

// =======================================================
// ================= PRESET RUNNER =======================
// =======================================================

void runPreset(Preset p) {
  Serial.println("Running preset: " + p.name);
  for (int i = 0; i < p.length; i++) {
    if (stopEffect) return;

    int cmd = p.sequence[i];
    if (cmd >= 1 && cmd <= NUM_EFFECTS)
      effects[cmd - 1]();
    else if (cmd == CMD_ALL_ON)
      turnAll(HIGH);
    else if (cmd == CMD_ALL_OFF)
      turnAll(LOW);
  }
}

// =======================================================
// ==================== EFFECTS ===========================
// =======================================================

void strobeAll() {
  for (int i = 0; i < 6; i++) {
    if (stopEffect) return;
    turnAll(HIGH);
    delay(beatDelay / 4);
    turnAll(LOW);
    delay(beatDelay / 4);
  }
}

void bounceAll() {
  for (int i = 0; i < NUM_LIGHTS; i++) {
    if (stopEffect) return;
    turnOne(i);
    delay(beatDelay / 4);
  }
  for (int i = NUM_LIGHTS - 2; i > 0; i--) {
    if (stopEffect) return;
    turnOne(i);
    delay(beatDelay / 4);
  }
  turnAll(LOW);
}

void chase() {
  for (int i = 0; i < 8; i++) {
    if (stopEffect) return;
    turnOne(i % NUM_LIGHTS);
    delay(beatDelay / 4);
  }
  turnAll(LOW);
}

void randomChaos() {
  for (int i = 0; i < 12; i++) {
    if (stopEffect) return;
    for (int j = 0; j < NUM_LIGHTS; j++)
      digitalWrite(lights[j], random(0, 2));
    delay(random(30, 120));
  }
  turnAll(LOW);
}

void wave() {
  for (int i = 0; i < NUM_LIGHTS; i++) {
    if (stopEffect) return;
    digitalWrite(lights[i], HIGH);
    delay(beatDelay / 4);
    digitalWrite(lights[i], LOW);
  }
}

void blinkAlternate() {
  for (int i = 0; i < 6; i++) {
    if (stopEffect) return;
    for (int j = 0; j < NUM_LIGHTS; j++)
      digitalWrite(lights[j], j % 2 == 0 ? HIGH : LOW);
    delay(beatDelay / 4);
    for (int j = 0; j < NUM_LIGHTS; j++)
      digitalWrite(lights[j], j % 2 == 0 ? LOW : HIGH);
    delay(beatDelay / 4);
  }
  turnAll(LOW);
}

void randomFade() {
  for (int i = 0; i < 12; i++) {
    if (stopEffect) return;
    for (int j = 0; j < NUM_LIGHTS; j++)
      analogWrite(lights[j], random(0, 256));
    delay(random(50, 150));
  }
  turnAll(LOW);
}

void whiteStrobe() {
  for (int i = 0; i < 8; i++) {
    if (stopEffect) return;
    setLightByIndex(WHITE, HIGH);
    delay(beatDelay / 8);
    setLightByIndex(WHITE, LOW);
    delay(beatDelay / 8);
  }
}
