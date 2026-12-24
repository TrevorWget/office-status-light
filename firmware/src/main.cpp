/*
 * IT Ops door status light - starter firmware
 *
 * Hardware: ESP32-C3 SuperMini (default) or ESP32-S3 DevKitC-1,
 *           3x WS2812B LEDs (1 per person, one chain of 3), 3 optional buttons.
 * Control:  Bluetooth Low Energy (BLE) GATT. No Wi-Fi is started at all.
 *
 * GATT service  7b1d0001-5c3a-4f0e-9a51-1d0d57a7c0de
 *   Status  7b1d0002-...  READ | WRITE | NOTIFY, 3 bytes [p0, p1, p2]
 *   Names   7b1d0003-...  READ | WRITE, UTF-8 "Name0|Name1|Name2" (<= 60 bytes)
 *   Config  7b1d0004-...  READ | WRITE, 2 bytes [brightness 1..255, flags]
 *                         flags bit0 = 1 -> buttons disabled
 *
 * Status byte values: 0 = off, 1 = green, 2 = yellow, 3 = red.
 * A write may be 2 bytes [person, value] or 3 bytes [p0, p1, p2].
 *
 * Serial console (115200) for bench testing: "s <person 0-2> <0-3>",
 * "all <0-3>", "b <1-255>", "n <a|b|c>", "?", "reset".
 */

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <NimBLEDevice.h>
#include <Preferences.h>

// ---------------------------------------------------------------- pins
#if defined(BOARD_C3_SUPERMINI)
// Avoid GPIO2/8/9 (strapping pins; GPIO8 is the on-board LED on most SuperMinis).
static const int PIN_LED_DATA = 4;
static const int PIN_BTN[3]   = {5, 6, 7};
#else  // ESP32-S3 DevKitC-1
static const int PIN_LED_DATA = 4;
static const int PIN_BTN[3]   = {5, 6, 7};
#endif

// ---------------------------------------------------------------- config
static const uint8_t NUM_PEOPLE    = 3;
static const uint8_t LEDS_PER_ZONE = 1;   // one RGB LED per person; raise it if you wire more per cell
static const uint8_t NUM_LEDS      = NUM_PEOPLE * LEDS_PER_ZONE;
static const uint8_t DEFAULT_BRIGHTNESS = 96;   // 0..255, keeps current modest
static const uint32_t DEBOUNCE_MS  = 40;
static const uint32_t SAVE_DELAY_MS = 2000;     // coalesce NVS writes
static const bool ENABLE_BUTTONS_DEFAULT = true;

enum Status : uint8_t { ST_OFF = 0, ST_GREEN = 1, ST_YELLOW = 2, ST_RED = 3 };

static const char *UUID_SVC    = "7b1d0001-5c3a-4f0e-9a51-1d0d57a7c0de";
static const char *UUID_STATUS = "7b1d0002-5c3a-4f0e-9a51-1d0d57a7c0de";
static const char *UUID_NAMES  = "7b1d0003-5c3a-4f0e-9a51-1d0d57a7c0de";
static const char *UUID_CONFIG = "7b1d0004-5c3a-4f0e-9a51-1d0d57a7c0de";

// Zone order top-to-bottom as seen on the door. Change names via BLE or serial.
static String g_names = "Person 1|Person 2|Person 3";

// ---------------------------------------------------------------- state
Adafruit_NeoPixel strip(NUM_LEDS, PIN_LED_DATA, NEO_GRB + NEO_KHZ800);
Preferences prefs;

uint8_t g_status[NUM_PEOPLE] = {ST_OFF, ST_OFF, ST_OFF};
uint8_t g_brightness = DEFAULT_BRIGHTNESS;
bool    g_buttonsEnabled = ENABLE_BUTTONS_DEFAULT;
bool    g_dirty = false;
uint32_t g_dirtySince = 0;
volatile bool g_notifyPending = false;

NimBLECharacteristic *chStatus = nullptr;

// ---------------------------------------------------------------- helpers
static uint32_t colorFor(uint8_t s) {
  switch (s) {
    case ST_GREEN:  return strip.Color(0, 255, 0);
    case ST_YELLOW: return strip.Color(255, 140, 0);  // WS2812 "yellow" looks greenish; add red-orange
    case ST_RED:    return strip.Color(255, 0, 0);
    default:        return 0;
  }
}

static void renderLeds() {
  strip.setBrightness(g_brightness);
  for (uint8_t p = 0; p < NUM_PEOPLE; p++) {
    uint32_t c = colorFor(g_status[p]);
    for (uint8_t i = 0; i < LEDS_PER_ZONE; i++) strip.setPixelColor(p * LEDS_PER_ZONE + i, c);
  }
  strip.show();
}

static void markDirty() {
  if (!g_dirty) g_dirtySince = millis();
  g_dirty = true;
}

static void saveNow() {
  prefs.putBytes("status", g_status, NUM_PEOPLE);
  prefs.putUChar("bright", g_brightness);
  prefs.putBool("btn", g_buttonsEnabled);
  prefs.putString("names", g_names);
  g_dirty = false;
}

static void publishStatus() {
  if (!chStatus) return;
  chStatus->setValue(g_status, NUM_PEOPLE);
  g_notifyPending = true;  // notify from loop(), not from a callback
}

static bool setStatus(uint8_t person, uint8_t value) {
  if (person >= NUM_PEOPLE || value > ST_RED) return false;
  if (g_status[person] == value) return true;
  g_status[person] = value;
  renderLeds();
  markDirty();
  publishStatus();
  Serial.printf("person %u -> %u\n", person, value);
  return true;
}

// Apply a status write: [person, value] or [p0, p1, p2]. Returns false if invalid.
static bool applyStatusWrite(const uint8_t *d, size_t n) {
  if (n == 2) return setStatus(d[0], d[1]);
  if (n == 3) {
    for (uint8_t i = 0; i < 3; i++) if (d[i] > ST_RED) return false;
    for (uint8_t i = 0; i < 3; i++) setStatus(i, d[i]);
    return true;
  }
  return false;
}

// ---------------------------------------------------------------- BLE callbacks
class StatusCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c) override {
    NimBLEAttValue v = c->getValue();
    if (!applyStatusWrite(v.data(), v.size())) {
      Serial.println("rejected status write");
    }
    c->setValue(g_status, NUM_PEOPLE);  // reads always return the real state
  }
};

class NamesCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c) override {
    std::string v = c->getValue();
    if (v.size() == 0 || v.size() > 60) return;
    g_names = String(v.c_str());
    c->setValue(g_names.c_str());
    markDirty();
  }
};

class ConfigCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c) override {
    NimBLEAttValue v = c->getValue();
    if (v.size() < 1) return;
    if (v[0] >= 1) g_brightness = v[0];
    if (v.size() >= 2) g_buttonsEnabled = !(v[1] & 0x01);
    uint8_t cfg[2] = {g_brightness, (uint8_t)(g_buttonsEnabled ? 0 : 1)};
    c->setValue(cfg, 2);
    renderLeds();
    markDirty();
  }
};

class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *) override { Serial.println("BLE client connected"); }
  void onDisconnect(NimBLEServer *) override {
    Serial.println("BLE client disconnected");
    NimBLEDevice::startAdvertising();  // keep connectable
  }
};

static void setupBle() {
  NimBLEDevice::init("ITOps-Status");
  NimBLEDevice::setPower(ESP_PWR_LVL_P3);

  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());
  NimBLEService *svc = server->createService(UUID_SVC);

  chStatus = svc->createCharacteristic(UUID_STATUS,
      NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::NOTIFY);
  chStatus->setCallbacks(new StatusCallbacks());
  chStatus->setValue(g_status, NUM_PEOPLE);

  NimBLECharacteristic *chNames = svc->createCharacteristic(UUID_NAMES,
      NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE);
  chNames->setCallbacks(new NamesCallbacks());
  chNames->setValue(g_names.c_str());

  NimBLECharacteristic *chCfg = svc->createCharacteristic(UUID_CONFIG,
      NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE);
  chCfg->setCallbacks(new ConfigCallbacks());
  uint8_t cfg[2] = {g_brightness, (uint8_t)(g_buttonsEnabled ? 0 : 1)};
  chCfg->setValue(cfg, 2);

  svc->start();
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(UUID_SVC);
  adv->setScanResponse(true);
  adv->start();
  Serial.println("BLE advertising as ITOps-Status");
}

// ---------------------------------------------------------------- buttons
struct Button { bool stable; bool lastRead; uint32_t changedAt; };
static Button btns[NUM_PEOPLE];

static void pollButtons() {
  if (!g_buttonsEnabled) return;
  uint32_t now = millis();
  for (uint8_t i = 0; i < NUM_PEOPLE; i++) {
    bool pressed = digitalRead(PIN_BTN[i]) == LOW;  // buttons to GND, internal pull-up
    Button &b = btns[i];
    if (pressed != b.lastRead) { b.lastRead = pressed; b.changedAt = now; }
    if (now - b.changedAt >= DEBOUNCE_MS && pressed != b.stable) {
      b.stable = pressed;
      if (pressed) setStatus(i, (g_status[i] + 1) % 4);  // green -> yellow -> red -> off
    }
  }
}

// ---------------------------------------------------------------- serial console
static void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (!line.length()) return;
  int a = -1, b = -1;
  if (sscanf(line.c_str(), "s %d %d", &a, &b) == 2) {
    Serial.println(setStatus(a, b) ? "ok" : "bad args");
  } else if (sscanf(line.c_str(), "all %d", &a) == 1 && a >= 0 && a <= 3) {
    for (uint8_t i = 0; i < NUM_PEOPLE; i++) setStatus(i, a);
  } else if (sscanf(line.c_str(), "b %d", &a) == 1 && a >= 1 && a <= 255) {
    g_brightness = a; renderLeds(); markDirty(); Serial.println("ok");
  } else if (line.startsWith("n ")) {
    g_names = line.substring(2); markDirty(); Serial.println("ok");
  } else if (line == "reset") {
    prefs.clear(); Serial.println("cleared; rebooting"); delay(100); ESP.restart();
  } else {
    Serial.printf("status=%u,%u,%u bright=%u names=%s\n", g_status[0], g_status[1], g_status[2],
                  g_brightness, g_names.c_str());
    Serial.println("cmds: s <p 0-2> <v 0-3> | all <v> | b <1-255> | n <a|b|c> | reset | ?");
  }
}

// ---------------------------------------------------------------- setup / loop
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nIT Ops door status light");

  strip.begin();
  strip.clear();
  strip.show();

  for (uint8_t i = 0; i < NUM_PEOPLE; i++) {
    pinMode(PIN_BTN[i], INPUT_PULLUP);
    bool p = digitalRead(PIN_BTN[i]) == LOW;
    btns[i] = {p, p, millis()};
  }

  prefs.begin("itops", false);
  if (prefs.getBytesLength("status") == NUM_PEOPLE) prefs.getBytes("status", g_status, NUM_PEOPLE);
  for (uint8_t i = 0; i < NUM_PEOPLE; i++) if (g_status[i] > ST_RED) g_status[i] = ST_OFF;
  g_brightness = prefs.getUChar("bright", DEFAULT_BRIGHTNESS);
  g_buttonsEnabled = prefs.getBool("btn", ENABLE_BUTTONS_DEFAULT);
  g_names = prefs.getString("names", g_names);

  renderLeds();
  setupBle();

  // brief boot sweep so you can see every zone works
  for (uint8_t i = 0; i < NUM_PEOPLE; i++) setStatus(i, g_status[i]);
}

void loop() {
  pollButtons();
  handleSerial();

  if (g_notifyPending && chStatus) {
    g_notifyPending = false;
    chStatus->notify();
  }
  if (g_dirty && millis() - g_dirtySince >= SAVE_DELAY_MS) saveNow();
  delay(5);
}
