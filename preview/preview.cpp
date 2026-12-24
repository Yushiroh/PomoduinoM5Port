// Browser side of the app: the same app.cpp and screens.cpp as the Cardputer, compiled to WebAssembly.
// Only the thin hardware part differs: sound, brightness, saved settings and time come from page.html.
#include <emscripten.h>
#include "../src/screens.h"

EM_JS(void, js_tone, (int hz, int ms), { Module.onTone(hz, ms); });
EM_JS(void, js_toneOff, (), { Module.onToneOff(); });
EM_JS(void, js_volume, (int v), { Module.onVolume(v); });
EM_JS(void, js_brightness, (int v), { Module.onBrightness(v); });
EM_JS(void, js_flip, (int f), { Module.onFlip(f); });
EM_JS(int, js_battery, (), { return Module.battery; });
EM_JS(void, js_save, (int w, int b, int l, int r, int t, int v, int a, int f), { Module.onSave([ w, b, l, r, t, v, a, f ]); });

struct WebHal : Hal {
  void tone(int hz, int ms) override { js_tone(hz, ms); }
  void toneOff() override { js_toneOff(); }
  void volume(int v) override { js_volume(v); }
  void brightness(int v) override { js_brightness(v); }
  void flip(bool f) override { js_flip(f); }
  int battery() override { return js_battery(); }
  void save(const Settings &s) override { js_save(s.work, s.brk, s.longBrk, s.rounds, s.timer, s.volume, s.anim, s.flip); }
};
static WebHal hal;
static App app;
static Stage *stage;
static lgfx::LGFX_Sprite *canvas;
static uint16_t shown[W * H], backdrop[Stage::BACKDROP];

// M5GFX expects these from the board
namespace lgfx { inline namespace v1 {
unsigned long millis() { return (unsigned long)emscripten_get_now(); }
unsigned long micros() { return (unsigned long)(emscripten_get_now() * 1000); }
void delay(unsigned long) {}
void delayMicroseconds(unsigned int) {}
} }

extern "C" {
EMSCRIPTEN_KEEPALIVE uint8_t *pv_begin(int w, int b, int l, int r, int t, int v, int a, int f, uint32_t now) {
  if (!canvas) { canvas = new lgfx::LGFX_Sprite(); canvas->setColorDepth(16); canvas->createSprite(240, 135); }
  Settings s;
  if (w > 0) { s.work = w; s.brk = b; s.longBrk = l; s.rounds = r; s.timer = t; s.volume = v; s.anim = a; s.flip = f; }
  delete stage; stage = new Stage(); stage->begin(canvas, backdrop);
  app = App();
  app.begin(&hal, s, now);
  return (uint8_t *)canvas->getBuffer();
}
EMSCRIPTEN_KEEPALIVE void pv_tick(uint32_t now) { app.tick(now); }
EMSCRIPTEN_KEEPALIVE void pv_key(int k, uint32_t now) { app.key((char)k, now); }
// anim = the animations' clock: real time, also when the app's time runs 60 times faster.
// Returns 0 = nothing painted, else 1 + the pixels the Cardputer would send to its screen.
EMSCRIPTEN_KEEPALIVE int pv_draw(uint32_t anim) {
  if (!stage->frame(app, anim, app.takeDirty())) return 0;
  Band b[27]; int px = 1;
  for (int i = 0, n = stage->changes(shown, b); i < n; i++) px += b[i].w * b[i].h;
  return px;
}
EMSCRIPTEN_KEEPALIVE void pv_jump(int phase, uint32_t leftMs, uint32_t now) { app.jump((Phase)phase, leftMs, now); }
EMSCRIPTEN_KEEPALIVE int pv_ringing() { return app.ringing(); }
EMSCRIPTEN_KEEPALIVE const char *pv_version() { return APP_NAME " " APP_VERSION; }
}
