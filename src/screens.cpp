#include "screens.h"
#include <stdio.h>

namespace {
namespace fonts = lgfx::fonts;
using Canvas = lgfx::LGFX_Sprite;
using lgfx::textdatum_t;

const int W = 240, MID = W / 2;
constexpr uint16_t rgb(int r, int g, int b) { return (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3); }
// v1's colours, a little lighter so they read well on black: yellow work, green break, blue menus, red keys
const uint16_t C_BLACK = 0, C_WHITE = 0xFFFF, C_GREY = rgb(165, 165, 175), C_DARK = rgb(48, 48, 58), C_BAR = rgb(24, 24, 32);
const uint16_t C_YELLOW = rgb(255, 214, 0), C_GREEN = rgb(60, 225, 110), C_CYAN = rgb(70, 200, 255),
               C_BLUE = rgb(105, 150, 255), C_ORANGE = rgb(255, 150, 50), C_RED = rgb(255, 100, 90);

struct Hint { const char *key, *what; };

void text(Canvas &cv, const char *s, int x, int y, uint16_t color, const lgfx::IFont *font, textdatum_t datum = textdatum_t::middle_center) {
  cv.setFont(font);
  cv.setTextDatum(datum);
  cv.setTextColor(color);
  cv.drawString(s, x, y);
}

// Bottom line: keys in red (as in v1), what they do in grey, centred.
void hints(Canvas &cv, const Hint *h, int n) {
  cv.setFont(&fonts::Font2);
  const int inner = 4, between = 13;
  int w = (n - 1) * between;
  for (int i = 0; i < n; i++) w += cv.textWidth(h[i].key) + inner + cv.textWidth(h[i].what);
  int x = (W - w) / 2;
  for (int i = 0; i < n; i++) {
    text(cv, h[i].key, x, 118, C_RED, &fonts::Font2, textdatum_t::top_left);
    x += cv.textWidth(h[i].key) + inner;
    text(cv, h[i].what, x, 118, C_GREY, &fonts::Font2, textdatum_t::top_left);
    x += cv.textWidth(h[i].what) + between;
  }
}
template <int N> void hints(Canvas &cv, const Hint (&h)[N]) { hints(cv, h, N); }

void speaker(Canvas &cv, int x, int y, int volume, uint16_t color) {   // 26 px wide: icon + 5 bars, or a cross
  cv.fillRect(x, y + 3, 3, 5, color);
  cv.fillTriangle(x + 2, y + 5, x + 7, y, x + 7, y + 10, color);
  if (volume == 0) {
    cv.drawLine(x + 11, y + 2, x + 17, y + 8, C_RED);
    cv.drawLine(x + 17, y + 2, x + 11, y + 8, C_RED);
    return;
  }
  for (int i = 0; i < MAX_VOLUME; i++)
    cv.fillRect(x + 10 + i * 3, y + 8 - i * 2, 2, 2 + i * 2, i < volume ? color : C_DARK);
}

void batteryIcon(Canvas &cv, int x, int y, int level) {   // four steps: the value is only an estimate
  const uint16_t c = level < 15 ? C_RED : C_GREY;
  cv.drawRect(x, y, 21, 11, c);
  cv.fillRect(x + 21, y + 3, 2, 5, c);
  const int steps = level >= 80 ? 4 : level >= 55 ? 3 : level >= 30 ? 2 : level >= 5 ? 1 : 0;
  for (int i = 0; i < steps; i++) cv.fillRect(x + 3 + i * 4, y + 2, 3, 7, c);
}

void topBar(Canvas &cv, const App &app, const char *left) {
  cv.fillRect(0, 0, W, 18, C_BAR);
  text(cv, left, 5, 1, C_WHITE, &fonts::Font2, textdatum_t::top_left);
  int x = W - 5;
  if (app.battery >= 0) { x -= 23; batteryIcon(cv, x, 3, app.battery); x -= 8; }
  speaker(cv, x - 25, 3, app.cfg.volume, C_GREY);
}

uint16_t phaseColor(Phase p) {
  return p == Phase::Work ? C_YELLOW : p == Phase::Break ? C_GREEN : p == Phase::LongBreak ? C_CYAN : C_ORANGE;
}

void splash(Canvas &cv) {
  text(cv, "YushidoroM5", MID, 58, C_WHITE, &fonts::FreeSansBold12pt7b);
  text(cv, APP_NAME " " APP_VERSION, MID, 86, C_GREY, &fonts::Font2);
}

void menu(Canvas &cv, const App &app) {
  char b[40];
  topBar(cv, app, APP_NAME " " APP_VERSION);
  text(cv, "Select Mode:", MID, 32, C_BLUE, &fonts::FreeSansBold9pt7b);
  const auto row = [&](int y, const char *key, const char *name, const char *detail) {
    text(cv, key, 12, y, C_RED, &fonts::FreeSansBold12pt7b, textdatum_t::middle_left);
    text(cv, name, 32, y, C_WHITE, &fonts::FreeSansBold12pt7b, textdatum_t::middle_left);
    const lgfx::IFont *font = &fonts::Font2;
    cv.setFont(font);
    if (cv.textWidth(detail) > 74) font = &fonts::Font0;   // 99/99/99 x9
    text(cv, detail, W - 8, y + 1, C_GREY, font, textdatum_t::middle_right);
  };
  snprintf(b, sizeof b, "%d/%d/%d x%d", app.cfg.work, app.cfg.brk, app.cfg.longBrk, app.cfg.rounds);
  row(55, "1", "Pomodoro", b);
  snprintf(b, sizeof b, "%d min", app.cfg.timer);
  row(79, "2", "Timer", b);

  text(cv, "Volume", 12, 102, C_GREY, &fonts::Font2, textdatum_t::middle_left);
  if (app.cfg.volume == 0) text(cv, "Mute", 64, 102, C_RED, &fonts::Font2, textdatum_t::middle_left);
  else for (int i = 0; i < MAX_VOLUME; i++) cv.fillRoundRect(64 + i * 13, 97, 10, 10, 2, i < app.cfg.volume ? C_BLUE : C_DARK);
  if (app.pomodoros) {
    snprintf(b, sizeof b, "Done: %d", app.pomodoros);
    text(cv, b, W - 8, 102, C_YELLOW, &fonts::Font2, textdatum_t::middle_right);
  }
  hints(cv, {{"1 2", "pick"}, {"; .", "volume"}, {"G0", "turn screen"}});
}

void setup(Canvas &cv, const App &app) {
  const bool pomo = app.screen == Screen::PomoSetup;
  static const char *const LABEL[4] = {"Set work time (Minutes):", "Set break time (Minutes):", "Set long break (Minutes):", "Rounds before long break:"};
  static const uint16_t COLOR[4] = {C_YELLOW, C_GREEN, C_CYAN, C_WHITE};
  const int value = !pomo ? app.cfg.timer : app.step == 0 ? app.cfg.work : app.step == 1 ? app.cfg.brk : app.step == 2 ? app.cfg.longBrk : app.cfg.rounds;
  const uint16_t color = pomo ? COLOR[app.step] : C_ORANGE;
  char b[8];

  topBar(cv, app, pomo ? "POMO MODE" : "TIMER MODE");
  if (pomo) for (int i = 0; i < 4; i++) cv.fillCircle(MID - 15 + i * 11, 8, i == app.step ? 4 : 2, i <= app.step ? COLOR[i] : C_GREY);
  text(cv, pomo ? LABEL[app.step] : "Set Timer (Minutes):", MID, 33, C_WHITE, &fonts::FreeSans9pt7b);
  snprintf(b, sizeof b, "%d", value);
  text(cv, b, MID, 79, color, &fonts::DejaVu56);

  const auto side = [&](int x, int y, const char *key, const char *what) {
    cv.drawRoundRect(x - 10, y - 11, 21, 22, 4, C_GREY);          // drawn as a key: ; and . are tiny on this screen
    text(cv, key, x + 1, y - (*key == '.' ? 4 : *key == ';' ? 3 : 0), C_RED, &fonts::FreeSansBold12pt7b);
    text(cv, what, x + 24, y, C_GREY, &fonts::Font2);
  };
  side(16, 65, ";", "+1");
  side(16, 93, ".", "-1");
  side(200, 65, "=", "+5");
  side(200, 93, "-", "-5");
  if (!pomo) hints(cv, {{"Enter", "start"}, {"Del", "back"}});
  else if (app.step < 3) hints(cv, {{"Enter", "next"}, {"Space", "start"}, {"Del", "back"}});
  else hints(cv, {{"Enter", "start"}, {"Del", "back"}});
}

// Rounds: full = finished, ring = now, dim dot = still to come or skipped.
void roundDots(Canvas &cv, const App &app, int x, int y) {
  for (int r = 1; r <= app.cfg.rounds; r++, x += 10) {
    const bool done = app.doneMask >> (r - 1) & 1;
    if (done) cv.fillCircle(x, y, 4, C_YELLOW);
    else if (r == app.round && app.phase == Phase::Work) cv.drawCircle(x, y, 4, C_YELLOW);
    else cv.fillCircle(x, y, 2, C_GREY);
  }
}

void run(Canvas &cv, const App &app) {
  char b[24];
  const bool pomo = app.phase != Phase::Timer;
  const uint16_t color = phaseColor(app.phase);
  if (pomo) {
    snprintf(b, sizeof b, "Round %d/%d", app.round, app.cfg.rounds);
    topBar(cv, app, b);
    roundDots(cv, app, 82, 8);
  } else topBar(cv, app, "TIMER MODE");

  const char *label = app.paused ? "PAUSED" : app.phase == Phase::Work ? "WORK TIME!" : app.phase == Phase::Break ? "Break time!"
                    : app.phase == Phase::LongBreak ? "Long break!" : "Timer running...";
  if (app.flash()) cv.fillRect(0, 20, W, 20, color);
  text(cv, label, MID, 30, app.flash() ? C_BLACK : app.paused ? C_WHITE : color, &fonts::FreeSansBold9pt7b);

  const int s = app.remainingSec();
  snprintf(b, sizeof b, "%02d:%02d", s / 60, s % 60);
  if (app.ask == Ask::None) {
    text(cv, b, MID, 75, app.paused ? C_GREY : color, &fonts::DejaVu72);
  } else {
    cv.drawRoundRect(14, 46, W - 28, 54, 6, C_RED);
    text(cv, app.ask == Ask::Quit ? (pomo ? "Quit the session?" : "Quit the timer?") : "Skip this work round?", MID, 62, C_WHITE, &fonts::FreeSansBold9pt7b);
    snprintf(b, sizeof b, "%02d:%02d left", s / 60, s % 60);
    text(cv, b, MID, 85, app.paused ? C_GREY : color, &fonts::Font2);
  }

  // progress: fills from left to right
  cv.fillRoundRect(8, 105, W - 16, 8, 4, C_DARK);
  const int w = (int)((uint64_t)app.elapsedMs() * (W - 16) / app.durationMs());
  if (w > 0) { cv.setClipRect(8, 105, w, 8); cv.fillRoundRect(8, 105, W - 16, 8, 4, app.paused ? C_GREY : color); cv.clearClipRect(); }

  if (app.ringing()) hints(cv, {{"Any key", "stops the sound"}});
  else if (app.ask != Ask::None) hints(cv, {{"Enter", "yes"}, {"Del", "no"}});
  else {
    const Hint pause = {"Space", app.paused ? "resume" : "pause"};
    if (pomo) hints(cv, {pause, {"S", "skip"}, {"Del", "quit"}});
    else hints(cv, {pause, {"Del", "quit"}});
  }
}

void finished(Canvas &cv, const App &app) {
  char b[40];
  const bool pomo = app.phase != Phase::Timer;
  topBar(cv, app, pomo ? "POMO MODE" : "TIMER MODE");
  const uint16_t color = pomo ? C_YELLOW : C_ORANGE;
  if (app.flash()) cv.fillRect(0, 24, W, 32, color);
  text(cv, pomo ? "Session Finished!" : "Timer Finished!", MID, 40, app.flash() ? C_BLACK : color, &fonts::FreeSansBold12pt7b);
  if (pomo) snprintf(b, sizeof b, "%d of %d rounds done", app.doneInSet(), app.cfg.rounds);
  else snprintf(b, sizeof b, "%d minute%s", app.cfg.timer, app.cfg.timer == 1 ? "" : "s");
  text(cv, b, MID, 74, C_WHITE, &fonts::FreeSans9pt7b);
  if (pomo) {
    snprintf(b, sizeof b, "Pomodoros since start-up: %d", app.pomodoros);
    text(cv, b, MID, 96, C_GREY, &fonts::Font2);
  }
  if (app.ringing()) hints(cv, {{"Any key", "stops the sound"}});
  else hints(cv, {{"Space", "again"}, {"Del", "menu"}});
}
}  // namespace

void drawScreen(Canvas &cv, const App &app) {
  cv.fillScreen(C_BLACK);
  switch (app.screen) {
    case Screen::Splash: splash(cv); break;
    case Screen::Menu: menu(cv, app); break;
    case Screen::PomoSetup:
    case Screen::TimerSetup: setup(cv, app); break;
    case Screen::Run: run(cv, app); break;
    case Screen::Finished: finished(cv, app); break;
  }
}
