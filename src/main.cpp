// YushiPomo for the M5Stack Cardputer ADV: Pomodoro and timer, no Wi-Fi.
// This file is only the hardware side (keys, screen, speaker, battery, saved settings). What the app does is in
// app.cpp and how it looks in screens.cpp; the browser preview (preview/) runs those same two files.
#include <M5Cardputer.h>
#include <Preferences.h>
#include "app.h"
#include "screens.h"

static M5Canvas canvas(&M5Cardputer.Display);
static App app;

struct CardputerHal : Hal {
  int landscape = 0;   // the rotation that makes the panel wide: 0 or 1, depending on the M5GFX version

  void tone(int hz, int ms) override { M5Cardputer.Speaker.tone(hz, ms, 0, true); }   // plays in the background
  void toneOff() override { M5Cardputer.Speaker.stop(0); }
  void volume(int v) override { M5Cardputer.Speaker.setVolume((uint8_t)v); }
  void brightness(int v) override { M5Cardputer.Display.setBrightness((uint8_t)v); }
  void flip(bool upsideDown) override { M5Cardputer.Display.setRotation(landscape + (upsideDown ? 2 : 0)); }
  int battery() override { return M5Cardputer.Power.getBatteryLevel(); }

  // NVS, own name so it shares the flash with TeachingPal and MorseTree
  void save(const Settings &s) override {
    Preferences p;
    if (!p.begin("yushipomo", false)) return;
    p.putInt("work", s.work);
    p.putInt("break", s.brk);
    p.putInt("long", s.longBrk);
    p.putInt("rounds", s.rounds);
    p.putInt("timer", s.timer);
    p.putInt("volume", s.volume);
    p.putBool("flip", s.flip);
    p.end();
  }
  Settings load() {
    Settings s;
    Preferences p;
    if (!p.begin("yushipomo", true)) return s;   // first start: the defaults
    s.work = p.getInt("work", s.work);
    s.brk = p.getInt("break", s.brk);
    s.longBrk = p.getInt("long", s.longBrk);
    s.rounds = p.getInt("rounds", s.rounds);
    s.timer = p.getInt("timer", s.timer);
    s.volume = p.getInt("volume", s.volume);
    s.flip = p.getBool("flip", s.flip);
    p.end();
    return s;
  }
} hal;

// New presses only. isChange() misses a press that comes together with a release, so compare the held keys ourselves.
static void readKeys() {
  static uint64_t before = 0;
  uint64_t held = 0;
  for (const auto &p : M5Cardputer.Keyboard.keyList())
    if (p.x >= 0 && p.x < 14 && p.y >= 0 && p.y < 4) held |= 1ULL << (p.y * 14 + p.x);
  uint64_t pressed = held & ~before;
  before = held;
  while (pressed) {
    const int i = __builtin_ctzll(pressed);
    pressed &= pressed - 1;
    const uint8_t v = _key_value_map[i / 14][i % 14].value_first;
    const char k = v == KEY_ENTER ? KEY_CH_ENTER : v == KEY_BACKSPACE ? KEY_CH_DEL : v >= ' ' && v < 0x7F ? (char)v : 0;
    app.key(k, millis());   // 0 = a key without a job (Tab, Fn ...): still stops the alarm and wakes the screen
  }
  if (M5Cardputer.BtnA.wasPressed()) app.key(KEY_CH_TURN, millis());
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(0);
  if (M5Cardputer.Display.width() < M5Cardputer.Display.height()) hal.landscape = 1;
  canvas.setColorDepth(16);
  canvas.createSprite(240, 135);
  app.begin(&hal, hal.load(), millis());
}

void loop() {
  M5Cardputer.update();
  readKeys();
  app.tick(millis());
  if (app.takeDirty()) {          // only when something changed, and as one finished picture: no flicker
    drawScreen(canvas, app);
    canvas.pushSprite(0, 0);
  }
  delay(2);
}
