// Tests of the app logic on the PC, with a fake Cardputer. Run: test/run.sh
#include <stdio.h>
#include <vector>
#include "../src/app.h"

static int failed = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { failed++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Fake : Hal {
  int tones = 0, offs = 0, vol = -1, bright = -1, saves = 0, batt = 80; bool flipped = false; Settings last;
  void tone(int, int) override { tones++; }
  void toneOff() override { offs++; }
  void volume(int v) override { vol = v; }
  void brightness(int v) override { bright = v; }
  void flip(bool f) override { flipped = f; }
  int battery() override { return batt; }
  void save(const Settings &s) override { saves++; last = s; }
};
const uint32_t MIN = 60000;
const char DEL = KEY_CH_DEL, ENTER = KEY_CH_ENTER;

struct Rig {
  Fake hal; App app; uint32_t now;
  explicit Rig(Settings s = Settings(), uint32_t start = 0) : now(start) { app.begin(&hal, s, now); app.key('x', now); }
  void run(uint64_t ms, uint32_t step = 7) { while (ms) { uint32_t d = ms < step ? (uint32_t)ms : step; now += d; ms -= d; app.tick(now); } }
  void key(char k) { app.key(k, now); }
  void hush() { if (app.ringing()) key('x'); }
  void startPomo() { key('1'); key(' '); }
};
static bool in(const App &a, Phase p) { return a.screen == Screen::Run && a.phase == p; }

static void cycles(uint32_t start, uint32_t step) {   // three whole sessions, to the millisecond
  Rig r(Settings(), start);
  r.startPomo();
  uint32_t t0 = r.now;
  for (int set = 1; set <= 3; set++) {
    for (int round = 1; round <= 4; round++) {
      CHECK(in(r.app, Phase::Work) && r.app.round == round);
      r.run(25 * MIN - 1, step); CHECK(in(r.app, Phase::Work)); CHECK(r.app.remainingSec() == 1);
      r.run(1); CHECK(in(r.app, round == 4 ? Phase::LongBreak : Phase::Break));
      CHECK(r.app.remainingMs() == (round == 4 ? 15 : 5) * MIN);
      CHECK(r.app.ringing()); CHECK(r.app.pomodoros == (set - 1) * 4 + round);
      if (round < 4) { r.run(5 * MIN - 1, step); CHECK(in(r.app, Phase::Break)); r.run(1); }
    }
    r.run(15 * MIN, step);
    CHECK(r.app.screen == Screen::Finished && r.app.phase == Phase::LongBreak);
    CHECK(r.app.doneInSet() == 4);
    CHECK((uint32_t)(r.now - t0) == set * 130 * MIN);
    r.key(' '); CHECK(r.app.screen == Screen::Finished);   // the first key only stops the alarm
    CHECK(!r.app.ringing()); r.key(' '); CHECK(in(r.app, Phase::Work) && r.app.doneMask == 0);
  }
}

int main() {
  cycles(0, 7);
  cycles(0, 1000);
  cycles(0xFFFFFFFFu - 40 * MIN, 13);                      // millis() wraps in the middle of round 2

  { // irregular loop: overshoot goes into the next phase, no drift
    Rig r; r.startPomo(); uint32_t t0 = r.now;
    while (r.app.pomodoros < 4) r.run(977, 977);
    CHECK(r.app.phase == Phase::LongBreak && r.app.elapsedMs() == r.now - t0 - 115 * MIN);
  }
  { // one huge gap ends the whole session once
    Rig r; r.startPomo(); r.run(500 * MIN, 500 * MIN);
    CHECK(r.app.screen == Screen::Finished && r.app.pomodoros == 4 && r.app.ringing());
  }
  { // pause for a long time, across the wrap
    Rig r(Settings(), 0xFFFFFFFFu - 90 * MIN); r.startPomo(); r.run(10 * MIN + 250);
    uint32_t left = r.app.remainingMs(); r.key(' '); CHECK(r.app.paused);
    r.run(30ull * 60 * MIN, 50); CHECK(r.app.paused && r.app.remainingMs() == left && r.app.pomodoros == 0);
    r.key(' '); r.run(left - 1); CHECK(in(r.app, Phase::Work)); r.run(1); CHECK(in(r.app, Phase::Break));
  }
  { // many pauses don't lose or add time
    Rig r; r.startPomo();
    for (int i = 0; i < 500; i++) { r.run(333); r.key(' '); r.run(777); r.key(' '); }
    CHECK(r.app.elapsedMs() == 500 * 333);
  }
  { // 0 or absurd saved values
    Settings s; s.work = 0; s.brk = -3; s.longBrk = 1000; s.rounds = 0; s.timer = 0; s.volume = 9;
    Rig r(s); CHECK(r.app.cfg.work == 1 && r.app.cfg.brk == 1 && r.app.cfg.longBrk == 99 && r.app.cfg.rounds == 1 && r.app.cfg.timer == 1 && r.app.cfg.volume == 5);
    r.startPomo(); r.run(MIN); CHECK(in(r.app, Phase::LongBreak));   // 1 round: straight to the long break
  }
  { // the number keys: 1 to 99, never 0, 1 minute is 1 minute
    Rig r; r.key('2'); for (int i = 0; i < 40; i++) r.key('.'); CHECK(r.app.cfg.timer == 1);
    r.key('-'); CHECK(r.app.cfg.timer == 1); r.key('='); CHECK(r.app.cfg.timer == 5); r.key('='); CHECK(r.app.cfg.timer == 10);
    r.key(';'); r.key(';'); r.key('='); CHECK(r.app.cfg.timer == 15); r.key('.'); r.key('-'); CHECK(r.app.cfg.timer == 10);
    for (int i = 0; i < 40; i++) r.key('='); CHECK(r.app.cfg.timer == 99); r.key(';'); CHECK(r.app.cfg.timer == 99);
    r.key(ENTER); CHECK(in(r.app, Phase::Timer) && r.app.remainingSec() == 99 * 60);
    r.run(99 * MIN - 1, 50); CHECK(r.app.screen == Screen::Run); r.run(1); CHECK(r.app.screen == Screen::Finished && r.app.ringing());
    r.key('x'); r.key(DEL); r.key('2'); for (int i = 0; i < 99; i++) r.key('.'); r.key(' ');
    CHECK(r.app.remainingSec() == 60); r.run(MIN); CHECK(r.app.screen == Screen::Finished); CHECK(r.app.pomodoros == 0);
    r.key('x'); r.key(' '); CHECK(in(r.app, Phase::Timer) && r.app.remainingSec() == 60);
  }
  { // setup pages forward and back
    Rig r; r.key('1'); r.key(ENTER); r.key(ENTER); r.key(ENTER); CHECK(r.app.step == 3);
    for (int i = 0; i < 9; i++) r.key(';'); CHECK(r.app.cfg.rounds == 9);
    r.key(DEL); CHECK(r.app.step == 2); r.key(ENTER); r.key(ENTER); CHECK(in(r.app, Phase::Work));
    for (int i = 1; i <= 9; i++) { r.run(25 * MIN, 500); if (i < 9) r.run(5 * MIN, 500); }
    CHECK(in(r.app, Phase::LongBreak) && r.app.doneInSet() == 9);
  }
  { // skip: a work round asks, isn't counted; breaks skip at once; no alarm
    Rig r; r.startPomo(); r.run(3 * MIN); int tones = r.hal.tones; r.key('s'); CHECK(r.app.ask == Ask::Skip && r.app.phase == Phase::Work);
    r.key(DEL); CHECK(r.app.ask == Ask::None && r.app.phase == Phase::Work); r.key('s'); r.key(ENTER);
    CHECK(in(r.app, Phase::Break) && r.app.elapsedMs() == 0 && r.app.pomodoros == 0 && r.app.doneMask == 0 && !r.app.ringing());
    r.key('s'); CHECK(in(r.app, Phase::Work) && r.app.round == 2); CHECK(r.hal.tones == tones);
    r.run(25 * MIN); r.hush(); r.key('/'); CHECK(r.app.round == 3); r.key('s'); r.key(ENTER); r.key('s'); r.key('s'); r.key(ENTER);
    CHECK(in(r.app, Phase::LongBreak)); r.key('s'); CHECK(r.app.screen == Screen::Finished && !r.app.ringing() && r.app.doneInSet() == 1);
  }
  { // skip while paused starts the next phase running
    Rig r; r.startPomo(); r.key(' '); r.key('s'); r.key(ENTER); CHECK(in(r.app, Phase::Break) && !r.app.paused);
  }
  { // Timer mode has no skip; quit asks, answers no / yes, the clock goes on meanwhile
    Rig r; r.key('2'); r.key(' '); r.key('s'); CHECK(r.app.ask == Ask::None);
    r.run(1234); r.key(DEL); CHECK(r.app.ask == Ask::Quit); r.run(1000); CHECK(r.app.elapsedMs() == 2234);
    r.key('x'); CHECK(r.app.ask == Ask::Quit); r.key(DEL); CHECK(r.app.ask == Ask::None && r.app.screen == Screen::Run);
    r.key(DEL); r.key(ENTER); CHECK(r.app.screen == Screen::Menu); r.run(20 * MIN); CHECK(r.app.screen == Screen::Menu && !r.app.ringing());
  }
  { // the phase ends while it asks: the question goes away, Enter then doesn't quit
    Rig r; r.startPomo(); r.run(25 * MIN - 500); r.key(DEL); r.run(600); CHECK(in(r.app, Phase::Break) && r.app.ask == Ask::None);
    r.key(ENTER); CHECK(in(r.app, Phase::Break) && !r.app.ringing());
  }
  { // alarm: beeps, any key stops only the alarm, stops by itself; mute keeps the flash
    Rig r; r.startPomo(); r.run(25 * MIN); int t = r.hal.tones; r.run(5000); CHECK(r.hal.tones - t >= 8);
    r.key(' '); CHECK(!r.app.ringing() && !r.app.paused && r.hal.offs == 1); t = r.hal.tones; r.run(5000); CHECK(r.hal.tones == t);
    r.run(5 * MIN - 10000); CHECK(in(r.app, Phase::Work) && r.app.ringing()); r.run(9999); CHECK(r.app.ringing()); r.run(1); CHECK(!r.app.ringing());
  }
  { Settings s; s.volume = 0; s.timer = 1; Rig r(s); CHECK(r.hal.vol == 0); r.key('2'); r.key(' '); r.run(MIN);
    CHECK(r.app.ringing() && r.app.flash()); r.run(400); CHECK(!r.app.flash()); CHECK(r.hal.tones == 0);
    r.run(59600 - 1); CHECK(r.app.ringing()); r.run(1); CHECK(!r.app.ringing() && r.app.screen == Screen::Finished); }
  { // volume 0-5, saved once the keys rest; G0 saved at once; starting saves
    Rig r; for (int i = 0; i < 9; i++) r.key(';'); CHECK(r.app.cfg.volume == 5 && r.hal.vol == 250); r.run(1400); CHECK(r.hal.saves == 0);
    r.run(200); CHECK(r.hal.saves == 1 && r.hal.last.volume == 5); r.run(10 * MIN); CHECK(r.hal.saves == 1);
    for (int i = 0; i < 9; i++) r.key('.'); CHECK(r.app.cfg.volume == 0 && r.hal.vol == 0); r.key(KEY_CH_TURN);
    CHECK(r.hal.flipped && r.hal.saves == 2 && r.hal.last.flip && r.hal.last.volume == 0);
    r.key('1'); r.key(';'); r.key(' '); CHECK(r.hal.saves == 3 && r.hal.last.work == 26); r.key(' '); CHECK(r.app.paused);
    CHECK(r.hal.saves == 3); }
  { // dims after 30 s, a key wakes and works, a new phase wakes
    Rig r; r.startPomo(); int b = r.hal.bright; r.run(29999); CHECK(!r.app.dimmed()); r.run(1); CHECK(r.app.dimmed() && r.hal.bright < b);
    r.key(' '); CHECK(!r.app.dimmed() && r.hal.bright == b && r.app.paused); r.key(' '); r.run(24 * MIN); CHECK(r.app.dimmed());
    r.run(MIN); CHECK(in(r.app, Phase::Break) && !r.app.dimmed() && r.hal.bright == b);
    r.run(5 * MIN); r.key(0); CHECK(!r.app.ringing()); }
  { // redraws only when something changes: once a second while it runs, never on a quiet menu
    Rig r; r.app.takeDirty(); int n = 0; for (int i = 0; i < 10000; i++) { r.run(1); n += r.app.takeDirty(); } CHECK(n == 0);
    r.startPomo(); r.app.takeDirty(); for (int i = 0; i < 10000; i++) { r.run(1); n += r.app.takeDirty(); } CHECK(n >= 10 && n <= 11);
    r.key(' '); r.app.takeDirty(); n = 0; for (int i = 0; i < 9000; i++) { r.run(1); n += r.app.takeDirty(); } CHECK(n == 0); }
  { // battery: smoothed, unknown stays unknown
    Rig r; CHECK(r.app.battery == 80); r.hal.batt = 40; r.run(5000); CHECK(r.app.battery < 80 && r.app.battery > 60);
    r.hal.batt = -2; r.run(5000); CHECK(r.app.battery < 0); }

  printf("%d checks, %d failed\n", checks, failed);
  return failed != 0;
}
