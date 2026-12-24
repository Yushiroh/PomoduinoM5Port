// YushiPomo for the M5Stack Cardputer ADV: Pomodoro and timer, no Wi-Fi.
// This file is only the hardware side (keys, screen, speaker, battery, saved settings). What the app does is in
// app.cpp and how it looks in screens.cpp, scenes.cpp and mascot.cpp; the browser preview runs those same files.
//
// Two tasks, so painting never holds up a key, the alarm or the countdown:
//  - loop() (core 1), every 2 ms: keys, time, alarm, saving.
//  - painter() (core 0, free because Wi-Fi is off): takes a copy of the app's state and paints it.
#include <M5Cardputer.h>
#include <Preferences.h>
#include "app.h"
#include "screens.h"

static M5Canvas canvas(&M5Cardputer.Display);
static App app;
static Stage stage;
static uint16_t *shown;                       // what the screen shows now: only differences are sent
static SemaphoreHandle_t appLock;             // guards app; held for microseconds
static volatile int wantBright = 160;         // the painter owns the display, so it does these two
static volatile bool wantFlip = false, showFps = false;

struct CardputerHal : Hal {
  void tone(int hz, int ms) override { M5Cardputer.Speaker.tone(hz, ms, 0, true); }   // plays in the background
  void toneOff() override { M5Cardputer.Speaker.stop(0); }
  void volume(int v) override { M5Cardputer.Speaker.setVolume((uint8_t)v); }
  void brightness(int v) override { wantBright = v; }
  void flip(bool upsideDown) override { wantFlip = upsideDown; }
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
    p.putInt("anim", s.anim);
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
    s.anim = p.getInt("anim", s.anim);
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
    if (k == 'f' && app.screen == Screen::Menu) showFps = !showFps;                      // pictures per second, to check the speed
    app.key(k, millis());   // 0 = a key without a job (Tab, Fn ...): still stops the alarm and wakes the screen
  }
  if (M5Cardputer.BtnA.wasPressed()) app.key(KEY_CH_TURN, millis());
}

static void painter(void *) {
  auto &d = M5Cardputer.Display;
  d.setRotation(0);
  const int landscape = d.width() >= d.height() ? 0 : 1;   // depends on the M5GFX version
  int bright = -1, flip = -1, frames = 0;
  uint32_t second = millis();
  Band bands[27];
  App view;
  for (;;) {
    xSemaphoreTake(appLock, portMAX_DELAY);
    const bool changed = app.takeDirty();
    view = app;
    xSemaphoreGive(appLock);

    if (wantBright != bright) { bright = wantBright; d.setBrightness((uint8_t)bright); }
    bool all = false;
    if ((int)wantFlip != flip) { flip = wantFlip; d.setRotation(landscape + (flip ? 2 : 0)); all = true; }

    if (stage.frame(view, millis(), changed || all)) {
      frames++;
      const int n = stage.changes(shown, bands);
      if (all) canvas.pushSprite(0, 0);
      else {
        d.startWrite();
        for (int i = 0; i < n; i++) {
          d.setClipRect(bands[i].x, bands[i].y, bands[i].w, bands[i].h);
          canvas.pushSprite(0, 0);
        }
        d.clearClipRect();
        d.endWrite();
      }
    }
    if (millis() - second >= 1000) { stage.fps = showFps ? frames : 0; frames = 0; second = millis(); }
    vTaskDelay(1);   // lets the core breathe
  }
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  canvas.setColorDepth(16);
  shown = (uint16_t *)heap_caps_calloc(240 * 135, 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!shown || !canvas.createSprite(240, 135)) {          // can't happen with this much memory free, but never crash silently
    M5Cardputer.Display.drawString("Not enough memory", 4, 4);
    for (;;) delay(1000);
  }
  stage.begin(&canvas, (uint16_t *)heap_caps_malloc(Stage::BACKDROP * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));   // slower, but fine without it
  M5Cardputer.Display.fillScreen(0);
  appLock = xSemaphoreCreateMutex();
  app.begin(&hal, hal.load(), millis());
  xTaskCreatePinnedToCore(painter, "painter", 8192, nullptr, 1, nullptr, 0);
}

void loop() {
  M5Cardputer.update();
  xSemaphoreTake(appLock, portMAX_DELAY);
  readKeys();
  app.tick(millis());
  xSemaphoreGive(appLock);
  delay(2);
}
