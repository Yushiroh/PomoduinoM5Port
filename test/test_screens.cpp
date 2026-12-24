// Runs every screen for minutes of make-believe time and checks the pictures: every pixel painted, nothing left over from
// the frame before, no hard flashing, no painting when nothing moves. Prints how much of a frame is sent to the screen.
// Run: test/screens.sh
#include <stdio.h>
#include <string.h>
#include <chrono>
#include "../src/screens.h"

namespace lgfx { inline namespace v1 {
unsigned long millis() { return 0; } unsigned long micros() { return 0; } void delay(unsigned long) {} void delayMicroseconds(unsigned int) {}
} }

struct Quiet : Hal { void tone(int, int) override {} void toneOff() override {} void volume(int) override {} void brightness(int) override {} void flip(bool) override {} int battery() override { return 80; } void save(const Settings &) override {} } hal;
static int failed = 0;
#define CHECK(c, ...) do { if (!(c)) { failed++; printf("FAIL %s: ", name); printf(__VA_ARGS__); puts(""); } } while (0)
static uint16_t shown[W * H];
static float bright(const uint16_t *b, int step = 3) {
  double s = 0; int n = 0;
  for (int i = 0; i < W * H; i += step) { const uint16_t c = swap16(b[i]); s += 0.3 * (c >> 11) / 31 + 0.59 * (c >> 5 & 63) / 63 + 0.11 * (c & 31) / 31; n++; }
  return (float)(s / n);
}

struct Rig {
  App app; Stage a, b; lgfx::LGFX_Sprite ca, cb; uint32_t now = 1000;
  explicit Rig(int anim) {
    ca.setColorDepth(16); ca.createSprite(W, H); cb.setColorDepth(16); cb.createSprite(W, H);
    static uint16_t backA[Stage::BACKDROP], backB[Stage::BACKDROP];
    a.begin(&ca, backA); b.begin(&cb, backB);
    Settings s; s.anim = anim; app.begin(&hal, s, now);
  }
};

static void film(const char *name, int anim, int seconds, void (*start)(Rig &), bool awake = true) {
  static Rig *r; delete r; r = new Rig(anim);
  start(*r);
  uint16_t *pa = (uint16_t *)r->ca.getBuffer(), *pb = (uint16_t *)r->cb.getBuffer();
  int frames = 0, worst = 0, turns = 0, maxTurns = 0, stale = 0; double sent = 0, us = 0, usMax = 0;
  float edge = -1; int dir = 0; uint32_t turnAt[64] = {};
  memset(shown, 0, sizeof shown);
  uint32_t moved = r->now, starts = r->app.starts; Screen sc = r->app.screen;
  const uint32_t end = r->now + seconds * 1000;
  while (r->now < end) {
    r->now += 11;
    if (awake && r->now % 9000 < 11) r->app.key(0, r->now);          // keeps it from dimming (and stops the alarm)
    r->app.tick(r->now);
    if (r->app.starts != starts || r->app.screen != sc) { starts = r->app.starts; sc = r->app.screen; moved = r->now; }
    const bool dirty = r->app.takeDirty(), curtain = r->now - moved < 700;
    if (!curtain) for (int i = 0; i < W * H; i++) pb[i] = 0x1FF8;      // pink: must be gone after painting
    const auto t0 = std::chrono::steady_clock::now();
    const bool drew = r->a.frame(r->app, r->now, dirty);
    const double u = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
    r->b.frame(r->app, r->now, dirty);
    if (!drew) continue;
    frames++; us += u; if (u > usMax) usMax = u;
    if (!curtain && memcmp(pa, pb, W * H * 2)) stale++;
    Band band[27]; int px = 0;
    for (int i = 0, n = r->a.changes(shown, band); i < n; i++) px += band[i].w * band[i].h;
    if (memcmp(shown, pa, W * H * 2)) stale += 1000;                   // the strips must cover every difference
    sent += px; if (px > worst) worst = px;
    if (!curtain) {                                                    // flashing = the whole picture's brightness going up and down
      const float l = bright(pa);
      if (edge < 0) edge = l;
      if ((dir >= 0 && l > edge) || (dir <= 0 && l < edge)) { edge = l; }
      else if (fabsf(l - edge) > 0.1f) {
        dir = l > edge ? 1 : -1; edge = l; turnAt[turns++ & 63] = r->now;
        int n = 0; for (uint32_t t : turnAt) n += t && r->now - t < 1000;
        if (n > maxTurns) maxTurns = n;
      }
    }
  }
  CHECK(stale == 0, "%d frames with pixels left over", stale);
  CHECK(maxTurns < 6, "flashes: %d turns in a second", maxTurns);
  printf("%-22s %5.1f pictures/s   sent on average %4.1f%%, at most %5.1f%%   painted in %4.0f us (this PC)\n", name, frames / (float)seconds, 100 * sent / (frames ? frames : 1) / (W * H), 100.0 * worst / (W * H), us / (frames ? frames : 1));
}

static void go(Rig &r, Phase p, uint32_t left) { r.app.key('x', r.now); r.app.jump(p, left, r.now); }
int main() {
  film("start-up and menu", 2, 40, [](Rig &) {});
  film("setting the times", 2, 20, [](Rig &r) { r.app.key('x', r.now); r.app.key('1', r.now); });
  film("work", 2, 120, [](Rig &r) { go(r, Phase::Work, 9999999); });
  film("work, evening", 2, 120, [](Rig &r) { go(r, Phase::Work, 400000); });
  film("last minute + alarm", 2, 90, [](Rig &r) { go(r, Phase::Work, 57000); });
  film("break", 2, 120, [](Rig &r) { go(r, Phase::Break, 200000); });
  film("long break", 2, 120, [](Rig &r) { go(r, Phase::LongBreak, 9999999); });
  film("timer", 2, 120, [](Rig &r) { go(r, Phase::Timer, 300000); });
  film("session finished", 2, 60, [](Rig &r) { go(r, Phase::LongBreak, 1000); });
  film("paused", 2, 20, [](Rig &r) { go(r, Phase::Work, 700000); r.app.key(' ', r.now); });
  film("quit?", 2, 20, [](Rig &r) { go(r, Phase::Work, 700000); r.app.key(8, r.now); });
  film("work, dimmed", 2, 120, [](Rig &r) { go(r, Phase::Work, 9999999); }, false);
  film("work, calm", 1, 120, [](Rig &r) { go(r, Phase::Work, 9999999); });
  film("break, calm", 1, 120, [](Rig &r) { go(r, Phase::Break, 200000); });
  film("work, off", 0, 60, [](Rig &r) { go(r, Phase::Work, 9999999); });
  film("long break, off", 0, 60, [](Rig &r) { go(r, Phase::LongBreak, 9999999); });
  film("menu, off", 0, 20, [](Rig &r) { r.app.key('x', r.now); });
  printf("%d failed\n", failed);
  return failed != 0;
}
