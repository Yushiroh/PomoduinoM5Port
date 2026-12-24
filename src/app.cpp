#include "app.h"

namespace {
const uint32_t SPLASH_MS = 2600, DIM_AFTER_MS = 30000, SAVE_AFTER_MS = 1500, BATTERY_EVERY_MS = 5000;
const uint32_t RING_PHASE_MS = 10000;   // work <-> break: the next phase is already running
const uint32_t RING_END_MS = 60000;     // timer or session finished
const int BRIGHT = 160, DIM = 30;
const int BEEP_HZ = 4000, BEEP_MS = 100, BEEP_STEP = 300, BEEP_PAUSE = 400;   // v1's beep
const uint8_t VOLUME[MAX_VOLUME + 1] = {0, 40, 80, 130, 185, 250};

int clampInt(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
uint32_t minutes(int m) { return (uint32_t)m * 60000u; }
uint32_t addSat(uint32_t a, uint32_t b) { return a + b < a ? UINT32_MAX : a + b; }
}  // namespace

void Settings::clamp() {
  work = clampInt(work, 1, MAX_MINUTES);
  brk = clampInt(brk, 1, MAX_MINUTES);
  longBrk = clampInt(longBrk, 1, MAX_MINUTES);
  timer = clampInt(timer, 1, MAX_MINUTES);
  rounds = clampInt(rounds, 1, MAX_ROUNDS);
  volume = clampInt(volume, 0, MAX_VOLUME);
  anim = clampInt(anim, 0, 2);
}

void App::begin(Hal *hal, const Settings &saved, uint32_t now) {
  hal_ = hal;
  cfg = saved_ = saved;
  cfg.clamp();
  last_ = now;
  hal_->flip(cfg.flip);
  hal_->volume(VOLUME[cfg.volume]);
  hal_->brightness(BRIGHT);
  readBattery();
}

void App::go(Screen s) { screen = s; ask = Ask::None; dirty_ = true; }

// ---------------------------------------------------------------- time
// Time is the sum of the millis() differences between ticks. Unsigned subtraction makes the wrap after 49.7 days
// harmless, nothing is added while paused, and what a phase runs over is carried into the next one: no drift.
void App::tick(uint32_t now) {
  const uint32_t dt = now - last_;
  last_ = now;
  if (!dt) return;

  idle_ = addSat(idle_, dt);
  if (ringing_) ringTick(dt);

  if (screen == Screen::Splash) {
    elapsed_ += dt;
    if (elapsed_ >= SPLASH_MS) go(Screen::Menu);
  } else if (screen == Screen::Run && !paused) {
    elapsed_ = addSat(elapsed_, dt);
    while (screen == Screen::Run && elapsed_ >= duration_) nextPhase(true, elapsed_ - duration_);
    if (remainingSec() != shownSec_) { shownSec_ = remainingSec(); dirty_ = true; }
  }

  if (ringing_) idle_ = 0;
  const bool dim = idle_ >= DIM_AFTER_MS;
  if (dim != dimmed_) { dimmed_ = dim; hal_->brightness(dim ? DIM : BRIGHT); }

  battMs_ += dt;
  if (battMs_ >= BATTERY_EVERY_MS) { battMs_ = 0; readBattery(); }

  if (!(cfg == saved_)) {            // written once the keys rest: spares the flash
    unsaved_ += dt;
    if (unsaved_ >= SAVE_AFTER_MS) saveNow();
  }
}

void App::readBattery() {            // the library estimates it from the voltage, so it jumps: smooth it
  const int b = hal_->battery();
  const int next = b < 0 ? -1 : battery < 0 ? b : (battery * 3 + b + 2) / 4;
  if (next != battery) { battery = next; dirty_ = true; }
}

void App::saveNow() {
  unsaved_ = 0;
  if (cfg == saved_) return;
  saved_ = cfg;
  hal_->save(cfg);
}

// ---------------------------------------------------------------- phases
void App::startPhase(Phase p, uint32_t carry) {
  phase = p;
  elapsed_ = carry;
  duration_ = minutes(p == Phase::Work ? cfg.work : p == Phase::Break ? cfg.brk : p == Phase::LongBreak ? cfg.longBrk : cfg.timer);
  shownSec_ = -1;
  paused = false;
  idle_ = 0;
  starts++;
  go(Screen::Run);
}

void App::startPomodoro() {
  saveNow();
  round = 1;
  doneMask = 0;
  startPhase(Phase::Work, 0);
}

void App::jump(Phase p, uint32_t leftMs, uint32_t now) {
  tick(now);
  stopRing();
  round = p == Phase::LongBreak ? cfg.rounds : 1;
  doneMask = p == Phase::Work || p == Phase::Timer ? 0 : (uint16_t)((1u << round) - 1);
  startPhase(p, 0);
  if (leftMs < duration_) elapsed_ = duration_ - leftMs;
}

void App::startTimer() {
  saveNow();
  startPhase(Phase::Timer, 0);
}

// The phase ended by itself (completed) or was skipped: skipped work isn't counted, and only a real end rings.
void App::nextPhase(bool completed, uint32_t carry) {
  switch (phase) {
    case Phase::Work:
      if (completed) { pomodoros++; doneMask |= (uint16_t)(1u << (round - 1)); }
      startPhase(round >= cfg.rounds ? Phase::LongBreak : Phase::Break, carry);
      if (completed) ring(2, RING_PHASE_MS);
      break;
    case Phase::Break:
      round++;
      startPhase(Phase::Work, carry);
      if (completed) ring(3, RING_PHASE_MS);
      break;
    case Phase::LongBreak:
    case Phase::Timer:
      idle_ = 0;
      go(Screen::Finished);
      if (completed) ring(4, RING_END_MS);
      break;
  }
}

// ---------------------------------------------------------------- sound: started here, continued by tick(), never waits
void App::click() { if (cfg.volume > 0) hal_->tone(BEEP_HZ, 60); }

void App::setVolume(int v) {
  cfg.volume = clampInt(v, 0, MAX_VOLUME);
  unsaved_ = 0;
  hal_->volume(VOLUME[cfg.volume]);
  click();
  dirty_ = true;
}

void App::ring(int beeps, uint32_t limit) {
  ringing_ = true;
  ringBeeps_ = beeps;
  ringLimit_ = limit;
  ringMs_ = 0;
  lastBeep_ = -1;
  ringTick(0);
  dirty_ = true;
}

void App::stopRing() {
  if (!ringing_) return;
  ringing_ = false;
  hal_->toneOff();
  dirty_ = true;
}

void App::ringTick(uint32_t dt) {
  ringMs_ = addSat(ringMs_, dt);
  if (ringMs_ >= ringLimit_) { stopRing(); return; }
  const uint32_t period = ringBeeps_ * BEEP_STEP + BEEP_PAUSE;
  int inGroup = (int)(ringMs_ % period) / BEEP_STEP;
  if (inGroup >= ringBeeps_) inGroup = ringBeeps_ - 1;
  const int beep = (int)(ringMs_ / period) * ringBeeps_ + inGroup;
  if (beep != lastBeep_) {
    lastBeep_ = beep;
    if (cfg.volume > 0) hal_->tone(BEEP_HZ, BEEP_MS);   // muted: the screen still flashes
  }
  if (flash() != shownFlash_) { shownFlash_ = flash(); dirty_ = true; }
}

// ---------------------------------------------------------------- keys
void App::wake() {
  idle_ = 0;
  if (dimmed_) { dimmed_ = false; hal_->brightness(BRIGHT); }
}

void App::setupKey(char k, int &value, int max) {
  int v = value;
  if (k == ';') v += 1;
  else if (k == '.') v -= 1;
  else if (k == '=') v = (v / 5 + 1) * 5;              // to the next 5: 25 -> 30, 1 -> 5
  else if (k == '-') v = (v - 1) / 5 * 5;
  else return;
  v = clampInt(v, 1, max);
  if (v != value) { value = v; unsaved_ = 0; dirty_ = true; }
}

void App::key(char k, uint32_t now) {
  tick(now);
  keys++;
  lastKey = k;
  wake();
  if (k == '`') k = KEY_CH_DEL;                        // Esc does the same as Del

  if (k == KEY_CH_TURN) {
    cfg.flip = !cfg.flip;
    hal_->flip(cfg.flip);
    dirty_ = true;
    saveNow();
    return;
  }
  if (ringing_) { stopRing(); return; }                // any key only stops the alarm

  switch (screen) {
    case Screen::Splash:
      go(Screen::Menu);
      break;

    case Screen::Menu:
      if (k == '1') { click(); step = 0; go(Screen::PomoSetup); }
      else if (k == '2') { click(); go(Screen::TimerSetup); }
      else if (k == '3') { cfg.anim = (cfg.anim + 2) % 3; unsaved_ = 0; click(); dirty_ = true; }   // full, calm, off
      else if (k == ';') setVolume(cfg.volume + 1);
      else if (k == '.') setVolume(cfg.volume - 1);
      break;

    case Screen::PomoSetup: {
      int *const field[4] = {&cfg.work, &cfg.brk, &cfg.longBrk, &cfg.rounds};
      if (k == KEY_CH_DEL) { if (step == 0) go(Screen::Menu); else { step--; dirty_ = true; } }
      else if (k == KEY_CH_ENTER && step < 3) { step++; dirty_ = true; }
      else if (k == KEY_CH_ENTER || k == ' ') startPomodoro();
      else setupKey(k, *field[step], step == 3 ? MAX_ROUNDS : MAX_MINUTES);
      break;
    }

    case Screen::TimerSetup:
      if (k == KEY_CH_DEL) go(Screen::Menu);
      else if (k == KEY_CH_ENTER || k == ' ') startTimer();
      else setupKey(k, cfg.timer, MAX_MINUTES);
      break;

    case Screen::Run:
      if (ask != Ask::None) {                          // the time goes on while it asks
        if (k == KEY_CH_ENTER) {
          if (ask == Ask::Quit) go(Screen::Menu); else nextPhase(false, 0);
        } else if (k == KEY_CH_DEL || k == ' ') { ask = Ask::None; dirty_ = true; }
      } else if (k == ' ') { paused = !paused; dirty_ = true; }
      else if (k == KEY_CH_DEL) { ask = Ask::Quit; dirty_ = true; }
      else if ((k == 's' || k == 'S' || k == '/') && phase != Phase::Timer) {
        if (phase == Phase::Work) { ask = Ask::Skip; dirty_ = true; }   // losing a work round needs a yes
        else nextPhase(false, 0);
      }
      else if (k == ';') setVolume(cfg.volume + 1);
      else if (k == '.') setVolume(cfg.volume - 1);
      break;

    case Screen::Finished:
      if (k == ' ') { if (phase == Phase::Timer) startTimer(); else startPomodoro(); }
      else if (k == KEY_CH_DEL) go(Screen::Menu);
      break;
  }
}
