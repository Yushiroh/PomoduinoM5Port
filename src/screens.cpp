#include "screens.h"
#include <stdio.h>
#include <string.h>

namespace {
namespace ft = lgfx::fonts;
using lgfx::textdatum_t;

const int MID = W / 2;
const uint16_t C_WHITE = 0xFFFF, C_GREY = rgb(190, 190, 202), C_DARK = rgb(56, 52, 70), C_BAR = rgb(20, 16, 30), C_INK = rgb(26, 14, 36);
// 2.0's colours: yellow work, green break, blue long break, orange timer, red keys
const uint16_t C_YELLOW = rgb(255, 214, 0), C_GREEN = rgb(60, 225, 110), C_CYAN = rgb(70, 200, 255), C_BLUE = rgb(105, 150, 255),
               C_ORANGE = rgb(255, 150, 50), C_RED = rgb(255, 118, 104);
const uint32_t COVER_MS = 170, REVEAL_MS = 250, FULL_MS = 33, CALM_MS = 100, DIM_MS = 200;
const int GW = 40, GH = 48;            // cell of a big digit

struct PhaseLook { uint16_t main, top, bottom, ink; };
PhaseLook look(Phase p) {              // time: light at the top, stronger below, on a dark outline
  switch (p) {
    case Phase::Work: return {C_YELLOW, rgb(255, 250, 206), rgb(255, 214, 40), rgb(48, 22, 40)};
    case Phase::Break: return {C_GREEN, rgb(250, 255, 236), rgb(190, 250, 150), rgb(12, 52, 60)};
    case Phase::LongBreak: return {C_CYAN, rgb(255, 255, 255), rgb(150, 218, 255), rgb(10, 12, 44)};
    default: return {C_ORANGE, rgb(255, 252, 226), rgb(255, 204, 110), rgb(66, 22, 52)};
  }
}
}  // namespace

// ------------------------------------------------------------------ letters
const Stage::Word &Stage::word(const char *s, const lgfx::IFont *f, bool outline) {
  Word *old = words_;
  for (Word &w : words_) {
    if (w.mask && w.font == f && w.outline == outline && !strcmp(w.s, s)) { w.used = ++tick_; return w; }
    if (w.used < old->used) old = &w;
  }
  Word &w = *old;                                      // the one not used for longest makes room
  free(w.mask);
  snprintf(w.s, sizeof w.s, "%s", s);
  w.font = f; w.outline = outline; w.used = ++tick_;
  scratch_.setFont(f);
  scratch_.setTextDatum(textdatum_t::top_left);
  scratch_.setTextColor(1);
  scratch_.fillScreen(0);
  scratch_.drawString(s, 2, 2);
  w.w = scratch_.textWidth(s); w.h = scratch_.fontHeight();
  w.cols = w.w + 6 > W ? W : w.w + 6; w.rows = w.h + 5 > 40 ? 40 : w.h + 5;
  w.mask = (uint8_t *)calloc((size_t)(w.cols + 3) / 4 * w.rows, 1);
  if (!w.mask) return w;
  const auto on = [&](int x, int y) { return x >= 0 && y >= 0 && x < w.cols && y < w.rows && scratch_.readPixelValue(x, y) != 0; };
  static const int8_t O[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {1, 1}, {0, 2}};
  for (int y = 0; y < w.rows; y++) for (int x = 0; x < w.cols; x++) {
    int v = on(x, y) ? 2 : 0;
    if (outline) for (int i = 0; i < 8 && !v; i++) v = on(x - O[i][0], y - O[i][1]);
    w.mask[y * ((w.cols + 3) / 4) + (x >> 2)] |= v << (x & 3) * 2;
  }
  return w;
}

void Stage::put(const char *s, int x, int y, uint16_t c, const lgfx::IFont *f, textdatum_t d, bool outline, uint16_t ink) {
  const Word &w = word(s, f, outline);
  if (!w.mask) return;
  if ((int)d & 1) x -= w.w / 2; else if ((int)d & 2) x -= w.w;
  if ((int)d & 4) y -= w.h / 2;
  const int bytes = (w.cols + 3) / 4;
  const uint8_t *m = w.mask;
  for (int j = 0; j < w.rows; j++) for (int b = 0; b < bytes; b++) {
    uint8_t four = *m++;
    for (int px4 = x - 2 + b * 4; four; four >>= 2, px4++) if (four & 3) px.dot(px4, y - 2 + j, (four & 3) == 2 ? c : ink);
  }
}

void Stage::text(const char *s, int x, int y, uint16_t c, const lgfx::IFont *f, textdatum_t d) { put(s, x, y, c, f, d, false, 0); }
void Stage::label(const char *s, int x, int y, uint16_t c, const lgfx::IFont *f, uint16_t ink, textdatum_t d) { put(s, x, y, c, f, d, true, ink); }   // outlined: reads over any picture

void Stage::begin(lgfx::LGFX_Sprite *canvas, uint16_t *backdrop) {
  cv = canvas;
  backdrop_ = backdrop;
  scratch_.setColorDepth(1);
  scratch_.createSprite(W, 40);
  px.b = (uint16_t *)cv->getBuffer();
  memset(digits_, 0, sizeof digits_);
  int base = 60;                                       // where the middle of a digit really is
  cv->fillScreen(0);
  cv->setFont(&ft::DejaVu56); cv->setTextDatum(textdatum_t::middle_center); cv->setTextColor(C_WHITE);
  cv->drawString("0", 100, 60);
  int a = H, z = 0;
  for (int y = 0; y < H; y++) for (int x = 80; x < 120; x++) if (px.b[y * W + x]) { if (y < a) a = y; if (y > z) z = y; }
  if (z > a) base = (a + z + 1) / 2;
  for (int d = 0; d < 11; d++) {                       // M5GFX draws each digit once; keep it as fill + outline
    const char s[2] = {d == 10 ? ':' : (char)('0' + d), 0};
    cv->fillScreen(0);
    cv->drawString(s, 100, 60);
    const auto on = [&](int x, int y) { return px.b[(base - GH / 2 + y) * W + 100 - GW / 2 + x] != 0; };
    const auto fill = [&](int x, int y) { return on(x, y) || on(x - 1, y); };        // a pixel bolder
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
      int v = 0;
      if (fill(x, y)) v = 2;
      else for (int j = -3; j <= 2 && !v; j++) for (int i = -2; i <= 2 && !v; i++) if (i * i + j * j < 7 || (j == -3 && !i)) v = fill(x + i, y + j);
      digits_[d][y][x >> 2] |= v << (x & 3) * 2;
    }
  }
  cv->fillScreen(0);
}

void Stage::digit(int d, int cx, int cy, uint16_t top, uint16_t bottom) {
  for (int j = 0; j < GH; j++) {
    const int y = cy - GH / 2 + j;
    if (y < px.y0 || y >= px.y1) continue;
    const uint16_t c = mix(top, bottom, (j - 6) * 7);
    const uint8_t *r = digits_[d][j];
    for (int i = 0; i < GW; i++) {
      const int v = r[i >> 2] >> (i & 3) * 2 & 3;
      if (v) px.dot(cx - GW / 2 + i, y, v == 2 ? c : C_INK);
    }
  }
}

// mm:ss. A digit that changes rolls up and the new one follows from below; at the start they drop in one by one.
void Stage::bigTime(const App &app, int cx, int cy, uint16_t top, uint16_t bottom) {
  static const int8_t AT[5] = {-61, -25, 0, 25, 61};
  const int s = app.remainingSec();
  char t[8];
  snprintf(t, sizeof t, "%02d:%02d", s / 60 % 100, s % 60);
  if (strcmp(t, time_)) {
    for (int i = 0; i < 5; i++) if (t[i] != time_[i]) { before_[i] = time_[i]; rollAt_[i] = now_; }
    memcpy(time_, t, sizeof time_);
  }
  const float tick = s <= 10 && !app.paused ? 3 * bump(after(rollAt_[4], 320)) : 0;        // the last ten seconds hop
  for (int i = 0; i < 5; i++) {
    const int d = t[i] == ':' ? 10 : t[i] - '0', x = cx + AT[i];
    const float in = full_ ? outBack(clamp01((since(enterAt_) - COVER_MS - i * 45.0f) / 260)) : 1;
    if (in < 1 && since(enterAt_) < COVER_MS + 520) { digit(d, x, cy - (int)((1 - in) * 70), top, bottom); continue; }
    if (d == 10) {
      const float p = full_ && !app.paused ? 0.5f + 0.5f * wave(app.elapsedMs(), 1000, 0.25f) : 1;
      digit(d, x, cy, mix(top, C_INK, (int)(110 * (1 - p))), mix(bottom, C_INK, (int)(110 * (1 - p))));
      continue;
    }
    const float r = after(rollAt_[i], 260);
    if (r >= 1 || before_[i] < '0' || before_[i] > '9') { digit(d, x, cy - (int)tick, top, bottom); continue; }
    const float go = outBack(r);
    px.clip(x - GW / 2, cy - 26, GW, 50);
    if (r < 0.75f) digit(before_[i] - '0', x, cy - (int)lroundf(go * 46), top, bottom);
    digit(d, x, cy + (int)lroundf((1 - go) * 46), top, bottom);
    px.noClip();
  }
}

// ------------------------------------------------------------------ frame of every screen
void Stage::hints(const Hint *h, int n) {             // keys in red, what they do in grey, on a dark band of their own
  px.rect(0, GROUND, W, H - GROUND, C_BAR);
  const auto wide = [this](const char *s) { return word(s, &ft::Font2, false).w; };
  const int inner = 4, between = 12;
  int w = (n - 1) * between;
  for (int i = 0; i < n; i++) w += wide(h[i].key) + inner + wide(h[i].what);
  int x = (W - w) / 2;
  for (int i = 0; i < n; i++) {
    text(h[i].key, x, 119, C_RED, &ft::Font2, textdatum_t::top_left);
    x += wide(h[i].key) + inner;
    text(h[i].what, x, 119, C_GREY, &ft::Font2, textdatum_t::top_left);
    x += wide(h[i].what) + between;
  }
}

void Stage::topBar(const App &app, const char *left) {
  px.rect(0, 0, W, 16, C_BAR);
  text(left, 5, 0, C_WHITE, &ft::Font2, textdatum_t::top_left);
  int x = W - 5;
  if (app.battery >= 0) {                              // four steps: the value is only an estimate
    x -= 23;
    const uint16_t c = app.battery < 15 ? C_RED : C_GREY;
    px.rect(x, 2, 21, 11, c); px.rect(x + 1, 3, 19, 9, C_BAR); px.rect(x + 21, 5, 2, 5, c);
    const int steps = app.battery >= 80 ? 4 : app.battery >= 55 ? 3 : app.battery >= 30 ? 2 : app.battery >= 5 ? 1 : 0;
    for (int i = 0; i < steps; i++) px.rect(x + 3 + i * 4, 4, 3, 7, c);
    x -= 8;
  }
  x -= 25;
  px.rect(x, 5, 3, 5, C_GREY);
  for (int i = 0; i < 5; i++) px.rect(x + 3 + i, 5 - i, 1, 5 + 2 * i, C_GREY);
  if (app.cfg.volume == 0) { px.line(x + 11, 4, x + 17, 10, 0.5f, 0.5f, C_RED); px.line(x + 17, 4, x + 11, 10, 0.5f, 0.5f, C_RED); }
  else for (int i = 0; i < MAX_VOLUME; i++) px.rect(x + 10 + i * 3, 10 - i * 2, 2, 2 + i * 2, i < app.cfg.volume ? C_GREY : C_DARK);
  if (fps > 0) { char b[12]; snprintf(b, sizeof b, "%dfps", fps); text(b, x - 6, 0, C_GREEN, &ft::Font2, textdatum_t::top_right); }
}

void Stage::progressBar(const App &app, uint16_t c) {
  const int x = 6, y = 109, w = W - 12;
  if (app.paused) c = C_GREY;
  px.box(x - 1, y - 1, w + 2, 8, C_INK);
  px.box(x, y, w, 6, C_DARK);
  const int done = (int)((uint64_t)app.elapsedMs() * (w - 4) / app.durationMs()) + 4;
  px.box(x, y, done, 6, c);
  px.hline(x + 1, y + 1, done - 2, mix(c, C_WHITE, 130));
  px.hline(x + 1, y + 4, done - 2, mix(c, C_INK, 60));
  if (full_ && !app.paused) {                          // a shine runs along what is done
    const int at = (int)(now_ % 3200 * (W + 40) / 3200) - 20;
    for (int j = 0; j < 4; j++) for (int i = 0; i < 9; i++) if (at + i - j > x && at + i - j < x + done - 1) px.dotMix(at + i - j, y + 1 + j, C_WHITE, 130);
  }
  miniTomato(px, x + done - 1, y + 2 - (full_ && !app.paused ? (int)lroundf(1.2f * fabsf(wave(now_, 900))) : 0));   // rolls along as the marker
}

// ------------------------------------------------------------------ the mascot's moves
int Stage::pickAct(int n, uint32_t shortest, uint32_t longest) {   // something else every few seconds, never twice in a row
  if (still_) return act_ = 0;
  if (scene_ >= actEnd_ || act_ >= n) {
    seed_++;
    act_ = actEnd_ ? (act_ + 1 + (int)(rnd(seed_ * 31) * (n - 1))) % n : 0;
    actAt_ = scene_;
    actEnd_ = scene_ + shortest + (uint32_t)(rnd(seed_ * 17) * (longest - shortest));
    prop_ = 0;
  }
  return act_;
}

void Stage::show(const Pose &target, float speed) {
  const uint32_t dt = now_ - last_;
  if (poseNew_ || still_) { pose_ = target; poseNew_ = false; }
  else pose_.follow(target, 1 - expf(-(float)dt / speed));
}

void Stage::idleMoves(Pose &t, float strength) {
  if (still_) return;
  const float b = wave(now_, 2600);
  t.wide -= 0.012f * b * strength;
  t.tall += 0.022f * b * strength;
  t.leaf += 0.15f * b;
  if ((int32_t)(now_ - blinkAt_) >= 140) blinkAt_ = now_ + 1300 + (uint32_t)(rnd(now_) * 3600) - (rnd(now_ + 1) < 0.2f ? 1100 : 0);   // sometimes twice
  if ((int32_t)(now_ - blinkAt_) >= 0 && (t.eyes == Eyes::Open || t.eyes == Eyes::Wide || t.eyes == Eyes::Focus)) t.eyes = Eyes::Shut;
  const float k = full_ && keyAt_ ? clamp01(since(keyAt_) / 260.0f) : 1;                                                  // "you pressed something"
  if (k < 1) { t.hop += 5 * bump(k); t.tall += 0.05f * bump(k); t.leaf += bump(k); if (t.eyes == Eyes::Focus) t.eyes = Eyes::Open; }
}

void Stage::runMascot(const App &app, const Light &l) {
  const uint32_t ms = scene_, at = ms - actAt_;
  const bool lastMinute = app.remainingMs() < 60000 && app.durationMs() > 60000;
  Pose t;
  t.x = 38;
  enum { NONE, LAPTOP, BOOK, GLASS } prop = NONE;
  bool bubble = false, drop = false;
  float turn = 0, sip = 0;

  if (app.phase == Phase::Work) {
    t.y = 92; t.feet = false;
    switch (pickAct(3, 7000, 13000)) {
      case 0: {                                        // typing
        prop = LAPTOP;
        const float speed = lastMinute ? 190 : 290;
        const bool rest = at % 4200 > 3300 && !lastMinute;       // looks at what it wrote
        t.lx = -20; t.rx = 20; t.ly = 18 + (rest ? 0 : 2.4f * wave(ms, speed)); t.ry = 18 - (rest ? 0 : 2.4f * wave(ms, speed));
        t.eyes = Eyes::Focus; t.mouth = rest ? Mouth::Smile : Mouth::Flat; t.lookY = 1; t.lookX = rest ? 0 : 2 * wave(ms, 3100);
        t.lean = 0.02f * wave(ms, speed * 2);
        drop = at > 4000 && at < 5400;
        break;
      }
      case 1: {                                        // reading, a page every few seconds
        prop = BOOK;
        t.lx = -19; t.rx = 19; t.ly = 19; t.ry = 19;
        const float line = fmodf(at / 1100.0f, 1);
        t.lookX = between(-3, 3, smooth(line * 1.15f)); t.lookY = 1.5f;
        t.eyes = Eyes::Focus; t.mouth = at % 5000 > 3800 ? Mouth::Open : Mouth::Small;
        const uint32_t p = at % 3300;
        if (p > 2700) { turn = (p - 2700) / 600.0f; t.rx = between(19, -4, bump(turn)); t.ry = 17 - 5 * bump(turn); }
        break;
      }
      default:                                         // thinking, then the idea
        t.lx = -20; t.ly = 17; t.rx = 10; t.ry = 13 + wave(ms, 900);
        t.lookX = 2; t.lookY = -2.5f; t.lean = 0.05f; t.mouth = Mouth::Small; bubble = at > 400 && ms + 1500 < actEnd_;
        if (!bubble && at > 400) { t.rx = 20; t.ry = -20; t.eyes = Eyes::Happy; t.mouth = Mouth::Open; t.leaf = 1; t.hop = 2; }
    }
    if (lastMinute) { t.hop += 1.5f * fabsf(wave(ms, 520)); t.leaf += 0.5f; if (prop != LAPTOP) t.eyes = Eyes::Wide; drop = ms % 2600 < 1400; }
  } else if (app.phase == Phase::Break) {
    t.y = 104;
    switch (pickAct(4, 4200, 7500)) {
      case 0:                                          // waves at you
        t.lx = -27; t.ly = 3; t.rx = 27 + 3 * wave(ms, 520); t.ry = -20; t.eyes = Eyes::Happy; t.mouth = Mouth::Open; t.lean = 0.04f * wave(ms, 1040); break;
      case 1: {                                        // drinks
        prop = GLASS;
        const float up = smooth(at / 700.0f) * (at % 3400 > 2500 ? 0 : 1);
        t.rx = between(26, 21, up); t.ry = between(9, 19, up); t.lx = -24; t.ly = 7;
        t.lookY = 1.5f * up; t.lookX = 2 * up; t.eyes = up > 0.9f ? Eyes::Shut : Eyes::Happy; t.mouth = up > 0.9f ? Mouth::Sip : Mouth::Smile;
        sip = clamp01(at / 6500.0f); t.tall += 0.02f * wave(ms, 600) * up;
        break;
      }
      case 2: {                                        // a long stretch
        const float s = bump(fmodf(at / 3400.0f, 1));
        t.lx = between(-25, -14, s); t.rx = between(25, 14, s); t.ly = between(6, -31, s); t.ry = between(6, -31, s);
        t.tall = 1 + 0.13f * s; t.wide = 1 - 0.08f * s; t.leaf = s; t.eyes = s > 0.35f ? Eyes::Sleep : Eyes::Open; t.mouth = s > 0.35f ? Mouth::Yawn : Mouth::Smile; break;
      }
      default:                                         // looks around, rocks from foot to foot
        t.lookX = 4 * sinf(at / 800.0f); t.lookY = -1; t.lean = 0.07f * wave(at, 1500); t.footL = 2.5f * clamp01(wave(at, 1500)); t.footR = 2.5f * clamp01(-wave(at, 1500));
        t.ly = 6 + 3 * wave(at, 1500); t.ry = 6 - 3 * wave(at, 1500);
    }
  } else if (app.phase == Phase::LongBreak) {
    t.y = 108; t.cap = true; t.eyes = Eyes::Sleep;
    pickAct(3, 9000, 15000);
    const float b = still_ ? 0 : wave(ms, 4200);
    t.tall = 0.93f + 0.045f * b; t.wide = 1.05f - 0.03f * b; t.leaf = -0.5f * b;
    t.lx = -13; t.rx = 13; t.ly = 10 - 1.5f * b; t.ry = 10 - 1.5f * b;
    t.lean = act_ == 1 ? 0.07f : act_ == 2 ? -0.05f : 0.02f; t.mouth = act_ == 1 ? (b > 0 ? Mouth::Sip : Mouth::Small) : act_ == 2 ? Mouth::Smile : (b > 0.2f ? Mouth::Sip : Mouth::Flat);
  } else {                                             // timer: keeps an eye on the hourglass
    t.y = 110;
    switch (pickAct(3, 4500, 8000)) {
      case 0: t.lookX = 4; t.lookY = 0.5f; t.footR = 2.5f * (wave(ms, 640) > 0); t.lx = -21; t.ly = 11; t.rx = 21; t.ry = 11; t.lean = 0.03f; break;   // taps a foot
      case 1: t.lookX = 4; t.lookY = -1; t.rx = 11; t.ry = -12 + wave(ms, 1500); t.lx = -24; t.mouth = Mouth::Small; t.lean = 0.09f; break;                // hand over the eyes
      default: t.eyes = Eyes::Happy; t.lean = 0.09f * wave(ms, 900); t.ly = 4 + 5 * wave(ms, 900); t.ry = 4 - 5 * wave(ms, 900); t.hop = 1.5f * fabsf(wave(ms, 900)); break;   // hums a tune
    }
    if (lastMinute) { t.eyes = Eyes::Wide; t.hop += 2 * fabsf(wave(ms, 520)); t.mouth = Mouth::Open; }
  }

  if (app.phase != Phase::LongBreak || app.ringing() || app.ask != Ask::None || app.paused) idleMoves(t, app.paused ? 0.4f : 1);
  if (app.ringing()) {                                 // the bell: up it jumps
    const float j = still_ ? 0 : fabsf(wave(now_, 800));
    t.eyes = Eyes::Happy; t.mouth = Mouth::Open; t.lean = 0; t.lookX = t.lookY = 0; t.hop = 7 * j; t.leaf = 2 * j - 0.6f; t.tall = 0.95f + 0.1f * j; t.wide = 1.04f - 0.07f * j;
    t.lx = -26; t.rx = 26; t.ly = t.ry = -14 - 8 * j; t.cap = false; prop = NONE; bubble = drop = false; t.footL = t.footR = 0;
  } else if (app.ask == Ask::Quit || app.ask == Ask::Skip) {   // "really?"
    t.worry = 1; t.eyes = Eyes::Wide; t.mouth = Mouth::Wavy; t.lookX = 3; t.lookY = 0; t.lean = 0; t.leaf = -1; t.hop = 0; t.cap = false;
    t.lx = -7; t.rx = 7; t.ly = t.ry = 14 + (still_ ? 0 : 0.8f * wave(now_, 260)); prop = NONE; bubble = false; drop = true; t.footL = t.footR = 0;
  } else if (app.paused) {                             // stops in the middle of it and looks at you
    if (t.eyes != Eyes::Shut) t.eyes = Eyes::Wide;
    t.mouth = Mouth::Small; t.lookX = t.lookY = 0; t.lean = 0.07f; t.worry = 0.6f; drop = bubble = false; t.hop = 0;
  }
  show(t, app.ringing() ? 50 : 90);
  drawPom(px, pose_);

  prop_ = still_ ? 1 : clamp01(prop_ + (now_ - last_) / 260.0f);
  const float rise = (1 - outBack(prop_)) * 30;
  if (app.phase == Phase::Work) {
    deskFront(px, l);
    if (prop == LAPTOP) { px.clip(0, 16, W, 88); laptop(px, 38, 105 + (int)rise, ms); px.noClip(); }
    if (prop == BOOK) { px.clip(0, 16, W, 89); book(px, pose_.x, 98 + rise, turn); px.noClip(); }
  }
  if (prop == GLASS) glass(px, pose_.x + pose_.rx - 5, pose_.midY() + pose_.ry, 1 - sip);   // the hand holds it, so it comes after
  drawArms(px, pose_);
  const float head = pose_.midY() - POM_RY * pose_.tall;
  if (bubble) thinking(px, at, 16, 26);
  if (drop && !still_) { const float f = fmodf(now_ % 60000 / 1100.0f, 1); sweat(px, pose_.x + 23, head + 7 + 13 * f * f); }
  if (app.paused && !app.ringing() && app.ask == Ask::None) questionMark(px, pose_.x + 20, head - 6 + (still_ ? 0 : 1.6f * wave(now_, 1800)));
  if (pose_.cap && !still_ && !app.paused) zs(px, ms, 50, head - 2);
}

// ------------------------------------------------------------------ screens
void Stage::run(const App &app) {
  const PhaseLook k = look(app.phase);
  Light l;
  l.ms = scene_; l.full = full_;
  l.prog = clamp01((float)app.elapsedMs() / app.durationMs());
  // The slow scenery is painted about six times a second and copied in between.
  if (backdrop_ && !still_ && (int32_t)(backdropAt_ - enterAt_) >= 0 && since(backdropAt_) < 160) memcpy(px.b + 16 * W, backdrop_, BACKDROP * 2);
  else {
    switch (app.phase) {
      case Phase::Work: deskBack(px, l); break;
      case Phase::Break: gardenBack(px, l); gardenFront(px, l); break;
      case Phase::LongBreak: nightBack(px, l); nightFront(px, l); break;
      case Phase::Timer: desertBack(px, l); desertFront(px, l); break;
    }
    if (backdrop_) memcpy(backdrop_, px.b + 16 * W, BACKDROP * 2);
    backdropAt_ = now_;
  }
  if (full_) switch (app.phase) {
    case Phase::Work: break;
    case Phase::Break: gardenAir(px, l); break;
    case Phase::LongBreak: nightAir(px, l); break;
    case Phase::Timer: desertAir(px, l); break;
  }
  runMascot(app, l);

  bigTime(app, 153, 44, app.paused ? rgb(236, 236, 244) : k.top, app.paused ? rgb(176, 176, 196) : k.bottom);

  // what's going on, under the time
  const char *what = app.phase == Phase::Work ? "WORK TIME!" : app.phase == Phase::Break ? "Break time!" : app.phase == Phase::LongBreak ? "Long break!" : "Timer running";
  const lgfx::IFont *bold = &ft::FreeSansBold9pt7b;
  if (app.ringing()) {                                 // the banner breathes, bells swing; about once a second, never a hard flash
    const float s = still_ ? 0 : 0.5f + 0.5f * wave(now_, 900);
    const int w = 124 + (int)(8 * s);
    px.box(150 - w / 2, 71 - (int)s, w, 21 + (int)(2 * s), C_INK);
    px.box(151 - w / 2, 72 - (int)s, w - 2, 19 + (int)(2 * s), mix(k.main, C_WHITE, (int)(110 * s)));
    text(what, 150, 82, C_INK, bold);
    static const uint16_t BELL[] = {rgb(60, 26, 44), rgb(255, 204, 70), rgb(255, 238, 170)};
    static const char *const ART[] = {"....a....", "...aba...", "..abbba..", ".abcbbba.", ".abcbbba.", ".abcbbba.", "abbbbbbba", "aaaaaaaaa", "...aba..."};
    static const char *const TILT[] = {".....aa..", "...aabba.", "..abbbba.", ".abcbbbba", ".abcbbba.", "abcbbbba.", "abbbbba..", ".aabbab..", "...aa...."};
    const int a = still_ ? 0 : (int)lroundf(1.4f * wave(now_, 450));
    for (int side = 0; side < 2; side++) {
      const int x = side ? 150 + w / 2 - 5 : 150 - w / 2 - 4;
      if (a) px.sprite(TILT, x, 63, BELL, a > 0); else px.sprite(ART, x, 63, BELL);
    }
  } else if (app.ask != Ask::None) {
    const float g = full_ ? outBack(clamp01(since(askAt_) / 220.0f)) : 1;
    const char *q = app.ask == Ask::Skip ? "Skip this round?" : app.phase == Phase::Timer ? "Quit the timer?" : "Quit the session?";
    const int w = (int)(164 * g), h = (int)(24 * g);
    px.box(155 - w / 2, 82 - h / 2, w, h, C_RED);
    px.box(157 - w / 2, 84 - h / 2, w - 4, h - 4, rgb(62, 20, 44));
    if (g > 0.8f) text(q, 155, 82, C_WHITE, bold);
  } else {
    const uint32_t s = since(enterAt_);
    const bool go = full_ && s > COVER_MS + 100 && s < 1700 && app.elapsedMs() < 3000;      // a short cheer at the start
    const float pop = go ? 1 - outBack(clamp01((s - (s < 850 || app.phase != Phase::Work ? COVER_MS + 100 : 850)) / 260.0f)) : 0;
    label(app.paused ? "PAUSED" : go ? (app.phase == Phase::Work ? (s < 850 ? "Ready..." : "GO!") : app.phase == Phase::Timer ? "GO!" : app.doneMask >> (app.round - 1) & 1 ? "Well done!" : what) : what,
          app.phase == Phase::Timer ? 145 : 148, 81 + (int)(pop * 12), app.paused ? C_WHITE : k.bottom, bold, k.ink);
  }

  // round counter: little tomatoes, finished ones red
  char b[24];
  if (app.phase == Phase::Timer) topBar(app, "TIMER MODE");
  else {
    snprintf(b, sizeof b, "Round %d/%d", app.round, app.cfg.rounds);
    topBar(app, b);
    for (int r = 1, x = 80; r <= app.cfg.rounds; r++, x += 10) {
      const bool now = r == app.round && app.phase == Phase::Work;
      if (app.doneMask >> (r - 1) & 1) {
        const float g = r == app.round && dotAt_ ? after(dotAt_, 700) : 1;                  // pops when it is earned
        if (g < 1) { px.disc(x, 7, 7 * bump(g), mix(C_YELLOW, C_BAR, (int)(200 * g))); if (g < 0.25f) continue; }
        miniTomato(px, x, 7 - (int)(3 * bump(g)));
      } else if (now) { const float r2 = 3.2f + (full_ && !app.paused ? 0.7f * wave(now_, 1600) : 0); px.disc(x, 7, r2, C_YELLOW); px.disc(x, 7, r2 - 1.5f, C_BAR); }
      else px.disc(x, 7, 1.5f, rgb(120, 112, 134));
    }
  }
  progressBar(app, k.main);
  if (app.ringing()) hints({{"Any key", "stops the sound"}});
  else if (app.ask != Ask::None) hints({{"Enter", "yes"}, {"Del", "no"}});
  else {
    const Hint pause = {"Space", app.paused ? "resume" : "pause"};
    if (app.phase != Phase::Timer) hints({pause, {"S", "skip"}, {"Del", "quit"}});
    else hints({pause, {"Del", "quit"}});
  }
}

void Stage::finished(const App &app) {
  char b[40];
  const bool pomo = app.phase != Phase::Timer;
  Light l; l.ms = now_; l.full = full_;
  const uint16_t A = pomo ? rgb(66, 34, 88) : rgb(96, 40, 56), B = pomo ? rgb(98, 48, 112) : rgb(136, 60, 60);
  partyBack(px, l, A, B);
  if (full_) confetti(px, since(enterAt_));

  Pose t; t.x = 44; t.y = 113;
  const float jump = still_ ? 0 : fmodf(since(enterAt_) / 860.0f, 1), up = clamp01((jump - 0.22f) / 0.78f), h = 4 * up * (1 - up);   // crouch, leap, land
  const float crouch = jump < 0.22f ? bump(jump / 0.22f) : 0, big = app.ringing() || !full_ ? 1 : 0.55f;
  if (full_ || !still_) {
    t.hop = 17 * h * big; t.tall = 1 - 0.16f * crouch + 0.07f * h; t.wide = 1 + 0.1f * crouch - 0.05f * h; t.leaf = up > 0.5f ? 1.2f : -0.4f * crouch;
    t.lx = -25; t.rx = 25; t.ly = t.ry = 4 - 24 * h; t.footL = t.footR = 0;
    t.lean = 0.05f * ((int)(since(enterAt_) / 860) % 2 ? 1 : -1) * h;
  } else { t.ly = t.ry = -16; }
  t.eyes = Eyes::Happy; t.mouth = Mouth::Open;
  show(t, 28);
  for (int y = 0; y < 3; y++) px.hline((int)(t.x - 17 + y * y + h * 5), 112 + y, (int)(34 - 2 * y * y - h * 10), mix(A, C_INK, 170));   // shadow
  drawPom(px, pose_);
  drawArms(px, pose_);

  const float g = full_ ? clamp01((since(enterAt_) - 150.0f) / 420) : 1;
  const uint16_t c = pomo ? rgb(255, 226, 90) : rgb(255, 196, 120);
  label(pomo ? "Session Finished!" : "Timer Finished!", MID, 32 - (int)((1 - outBack(g)) * 40) + (app.ringing() && !still_ ? (int)lroundf(1.4f * wave(now_, 900)) : 0),
        c, &ft::FreeSansBold12pt7b, C_INK);
  if (pomo) {
    for (int r = 1; r <= app.cfg.rounds; r++) {        // the round's harvest, one after the other
      const float q = full_ ? clamp01((since(enterAt_) - 350.0f - r * 130) / 260) : 1;
      const int x = 154 + (int)((r - 1 - (app.cfg.rounds - 1) / 2.0f) * 14);
      if (q <= 0) continue;
      if (app.doneMask >> (r - 1) & 1) miniTomato(px, x, 58 - (int)(7 * bump(q))); else px.disc(x, 58, 2, rgb(150, 130, 168));
    }
    snprintf(b, sizeof b, "%d of %d rounds", app.doneInSet(), app.cfg.rounds);
    label(b, 154, 76, C_WHITE, &ft::FreeSansBold9pt7b, C_INK);
    snprintf(b, sizeof b, "Since start-up: %d", app.pomodoros);
    label(b, 154, 95, rgb(226, 214, 238), &ft::Font2, C_INK);
  } else {
    snprintf(b, sizeof b, "%d minute%s", app.cfg.timer, app.cfg.timer == 1 ? "" : "s");
    label(b, 154, 74, C_WHITE, &ft::FreeSansBold12pt7b, C_INK);
  }
  topBar(app, pomo ? "POMO MODE" : "TIMER MODE");
  if (app.ringing()) hints({{"Any key", "stops the sound"}});
  else hints({{"Space", "again"}, {"Del", "menu"}});
}

void Stage::menu(const App &app) {
  char b[40];
  const uint32_t ms = still_ ? 0 : now_;
  dotsBack(px, ms, rgb(48, 26, 54), rgb(58, 32, 64));
  label("Select Mode:", 88, 26, rgb(150, 184, 255), &ft::FreeSansBold9pt7b, C_INK);

  // Pom leans in from the right, looks at the cards and at you
  Pose t; t.y = 117;
  const float in = full_ ? outBack(clamp01((since(enterAt_) - 260.0f) / 420)) : 1;
  t.x = 212 + (1 - in) * 60;
  switch (pickAct(4, 3000, 5200)) {
    case 0: t.lookX = -4; t.lookY = -1; t.lean = -0.06f; break;
    case 1: t.lx = -22 + 3 * wave(ms, 520); t.ly = -21; t.eyes = Eyes::Happy; t.mouth = Mouth::Open; break;
    case 2: t.lookX = -4; t.lookY = 2; t.mouth = Mouth::Small; t.lean = -0.08f; break;
    default: t.lean = 0.06f * wave(ms, 1300); t.eyes = Eyes::Happy; break;
  }
  if (!t.ly || t.ly == 6) { t.lx = -21; t.ly = 9; }
  t.rx = 21; t.ry = 9;
  idleMoves(t);
  show(t);
  drawPom(px, pose_);
  drawArms(px, pose_);

  // two cards; the light moves from one to the other
  const float at = full_ ? 0.5f - 0.5f * cosf(clamp01(fmodf(now_ % 5200 / 2600.0f, 1) * 5 - 2) * 3.14159f) : 0;
  const float pos = !full_ ? -1 : now_ % 5200 < 2600 ? at : 1 - at;
  for (int i = 0; i < 2; i++) {
    const float enter = full_ ? outBack(clamp01((since(enterAt_) - 190.0f - i * 80) / 320)) : 1;
    const int x = 6 - (int)((1 - enter) * 190), y = 37 + i * 31;
    px.box(x, y, 164, 28, C_INK);
    px.box(x + 1, y + 1, 162, 26, i ? rgb(112, 58, 44) : rgb(122, 36, 58));
    px.hline(x + 2, y + 1, 160, i ? rgb(176, 98, 62) : rgb(190, 66, 84));
    const float lit = pos < 0 ? 0 : 1 - fabsf(pos - i);
    if (lit > 0.05f) {
      const uint16_t glow = mix(rgb(100, 60, 80), rgb(255, 226, 130), (int)(256 * lit));
      px.hline(x + 1, y, 162, glow); px.hline(x + 1, y + 27, 162, glow); px.rect(x, y + 1, 1, 26, glow); px.rect(x + 163, y + 1, 1, 26, glow);
    }
    const int bob = lit > 0.5f ? (int)lroundf(1.5f * fabsf(wave(now_, 900))) : 0;
    px.box(x + 6, y + 5, 18, 18, C_INK); px.box(x + 7, y + 6, 16, 15, rgb(240, 236, 240)); px.rect(x + 8, y + 19, 14, 2, rgb(180, 170, 190));
    text(i ? "2" : "1", x + 15, y + 14, rgb(196, 40, 52), &ft::FreeSansBold9pt7b);
    text(i ? "Timer" : "Pomodoro", x + 31, y + 3, C_WHITE, &ft::FreeSansBold9pt7b, textdatum_t::top_left);
    if (i) snprintf(b, sizeof b, "%d min", app.cfg.timer);
    else snprintf(b, sizeof b, "%d/%d/%d x%d", app.cfg.work, app.cfg.brk, app.cfg.longBrk, app.cfg.rounds);
    text(b, x + 32, y + 18, rgb(255, 214, 200), &ft::Font0, textdatum_t::top_left);
    if (!i) {                                          // icons: a tomato, an hourglass
      px.disc(x + 148, y + 15 - bob, 7.5f, C_INK); px.disc(x + 148, y + 15 - bob, 6.4f, rgb(232, 62, 50)); px.disc(x + 146, y + 13 - bob, 2, rgb(255, 170, 140));
      px.line(x + 144, y + 9 - bob, x + 152, y + 9 - bob, 1, 1, rgb(110, 196, 84)); px.line(x + 148, y + 9 - bob, x + 149, y + 5 - bob, 0.8f, 0.8f, rgb(110, 196, 84));
    } else {
      for (int j = 0; j < 15; j++) { const int w = (int)(1 + fabsf(j - 7.0f) * 0.75f); px.hline(x + 147 - w, y + 7 + j - bob, 2 * w + 1, j > 9 || (j > 3 && j < 7) ? rgb(255, 206, 100) : rgb(200, 226, 232)); }
      px.rect(x + 140, y + 5 - bob, 15, 2, rgb(222, 150, 96)); px.rect(x + 140, y + 22 - bob, 15, 2, rgb(222, 150, 96));
    }
  }

  label("Volume", 8, 107, C_WHITE, &ft::Font2, C_INK, textdatum_t::middle_left);
  if (app.cfg.volume == 0) label("Mute", 54, 107, C_RED, &ft::Font2, C_INK, textdatum_t::middle_left);
  else for (int i = 0; i < MAX_VOLUME; i++) {
    const int up = i == app.cfg.volume - 1 ? (int)(4 * bump(after(valueAt_, 260))) : 0;
    px.box(53 + i * 9, 102 - up, 8, 10, C_INK); px.box(54 + i * 9, 103 - up, 6, 8, i < app.cfg.volume ? C_BLUE : C_DARK);
  }
  static const char *const ANIM[3] = {"Off", "Calm", "Full"};
  label("3 Motion", 102, 107, C_WHITE, &ft::Font2, C_INK, textdatum_t::middle_left);
  label(ANIM[app.cfg.anim], 162, 107, C_YELLOW, &ft::Font2, C_INK, textdatum_t::middle_left);

  topBar(app, APP_NAME " " APP_VERSION);
  if (app.pomodoros) { miniTomato(px, 116, 7); snprintf(b, sizeof b, "x %d", app.pomodoros); text(b, 125, 0, C_YELLOW, &ft::Font2, textdatum_t::top_left); }
  hints({{"; .", "volume"}, {"3", "motion"}, {"G0", "turn screen"}});
}

void Stage::setup(const App &app) {
  const bool pomo = app.screen == Screen::PomoSetup;
  static const char *const LABEL[4] = {"Set work time (Minutes):", "Set break time (Minutes):", "Set long break (Minutes):", "Rounds before long break:"};
  static const uint16_t COLOR[4] = {C_YELLOW, C_GREEN, C_CYAN, rgb(255, 170, 170)};
  static const uint16_t BACK[4] = {rgb(76, 52, 40), rgb(26, 68, 62), rgb(28, 40, 86), rgb(78, 32, 58)};
  const int step = pomo ? app.step : 0;
  const uint16_t color = pomo ? COLOR[step] : C_ORANGE, back = pomo ? BACK[step] : rgb(86, 44, 40);
  dotsBack(px, still_ ? 0 : now_, back, mix(back, C_WHITE, 16));

  // Pom cheers more minutes and ducks for fewer
  Pose t; t.x = 151; t.y = 112;
  const float v = after(valueAt_, 420), b = bump(v);
  t.lookX = -3;
  idleMoves(t);
  if (v < 1) {
    t.hop = 0;
    if (valueDir_ > 0) { t.hop = 9 * b; t.ly = t.ry = 6 - 24 * b; t.eyes = Eyes::Happy; t.mouth = Mouth::Open; t.leaf = 1; }
    else { t.tall = 1 - 0.2f * b; t.wide = 1 + 0.13f * b; t.leaf = -0.6f; t.eyes = Eyes::Wide; t.mouth = Mouth::Small; }
  }
  show(t, 45);
  drawPom(px, pose_);
  drawArms(px, pose_);

  label(pomo ? LABEL[step] : "Set Timer (Minutes):", MID, 30, C_WHITE, &ft::FreeSans9pt7b, C_INK);
  const int hop = valueDir_ * (int)lroundf(9 * b), n = value_;
  const uint16_t top = mix(color, C_WHITE, 170);
  if (n < 10) digit(n, 86, 78 - hop, top, color);
  else { digit(n / 10, 68, 78 - hop, top, color); digit(n % 10, 104, 78 - (int)(hop * 0.7f), top, color); }

  const auto side = [&](int x, int y, const char *key, const char *what) {
    const bool down = press_ == *key && full_ && since(pressAt_) < 130;                      // the key on the screen goes down too
    px.box(x - 10, y - 11, 21, 23, C_INK);
    px.box(x - 9, y - 10 + down * 2, 19, 21 - down * 2, rgb(238, 234, 240));
    if (!down) px.rect(x - 8, y + 8, 17, 2, rgb(176, 168, 188));
    text(key, x + 1, y + down - (*key == '.' ? 5 : *key == ';' ? 4 : 1), rgb(196, 40, 52), &ft::FreeSansBold12pt7b);
    label(what, x + 23, y, C_WHITE, &ft::Font2, C_INK);
  };
  side(14, 62, ";", "+1"); side(14, 92, ".", "-1");
  side(203, 62, "=", "+5"); side(203, 92, "-", "-5");

  topBar(app, pomo ? "POMO MODE" : "TIMER MODE");
  if (pomo) for (int i = 0; i < 4; i++) px.disc(MID - 15 + i * 11, 7, i == step ? 3 + outBack(after(valueAt_, 300)) : 2, i <= step ? COLOR[i] : rgb(120, 112, 134));
  if (!pomo || step == 3) hints({{"Enter", "start"}, {"Del", "back"}});
  else hints({{"Enter", "next"}, {"Space", "start"}, {"Del", "back"}});
}

// Pom drops in, bounces, the name follows letter by letter.
void Stage::splash(const App &app) {
  const float s = full_ ? app.elapsedMs() : 9999;
  px.sky(0, H, rgb(96, 28, 56), rgb(214, 92, 66));
  for (int i = 0; i < 6; i++) {                        // soft light from behind
    const float r = 74 - i * 9 + (still_ ? 0 : 2 * wave(now_, 2600, i * 0.1f));
    if (i == 0 || i == 3) px.ellipse(MID, 62, r, r * 0.72f, i ? rgb(232, 124, 82) : rgb(200, 80, 66));
  }
  Pose t; t.x = MID; t.y = 88;
  const float fall = clamp01(s / 420);
  if (s < 420) { t.hop = 120 * (1 - fall * fall); t.tall = 1.1f; t.wide = 0.94f; t.leaf = 1.3f; t.eyes = Eyes::Wide; t.mouth = Mouth::Open; t.ly = t.ry = -14; }
  else if (s < 640) { const float q = bump((s - 420) / 220); t.tall = 1 - 0.32f * q; t.wide = 1 + 0.2f * q; t.eyes = Eyes::Shut; t.leaf = -q; }
  else if (s < 1000) { const float q = bump((s - 640) / 360); t.hop = 9 * q; t.tall = 1 + 0.05f * q; t.leaf = q; t.eyes = Eyes::Open; }
  else { t.eyes = Eyes::Happy; t.mouth = Mouth::Open; t.rx = 26 + (still_ ? 0 : 3 * wave(now_, 480)); t.ry = -19; t.lean = still_ ? 0 : 0.03f * wave(now_, 960); }
  poseNew_ = poseNew_ || s < 1000;
  show(t, 60);
  const float near = 1 - clamp01(t.hop / 120);
  px.ellipse(MID, 88, 26 * near * t.wide, 3.5f * near, rgb(120, 38, 58));
  drawPom(px, pose_);
  drawArms(px, pose_);
  if (s > 440 && s < 800) for (int i = -3; i <= 3; i++) if (i) {                              // dust
    const float q = (s - 440) / 360; px.disc(MID + i * (9 + 12 * q), 87 - 5 * q, 3 * (1 - q), rgb(255, 210, 170));
  }
  static const char NAME[] = "YushidoroM5";
  const lgfx::IFont *f = &ft::FreeSansBold12pt7b;
  int x = (W - word(NAME, f, true).w) / 2;
  for (int i = 0; NAME[i]; i++) {
    const char one[2] = {NAME[i], 0};
    const float q = clamp01((s - 760 - i * 55) / 300);
    const int w = word(one, f, true).w;
    if (q > 0) label(one, x, 95 + (int)((1 - outBack(q)) * 40), i > 8 ? rgb(255, 226, 90) : C_WHITE, f, rgb(74, 20, 46), textdatum_t::top_left);
    x += w;
  }
  if (s > 1600) label(APP_NAME " " APP_VERSION, MID, 125, rgb(255, 226, 190), &ft::Font2, rgb(74, 20, 46));
}

// ------------------------------------------------------------------ what changed, and when to paint
void Stage::notice(const App &app) {
  const bool moved = app.screen != screen_ || app.starts != starts_;
  if (moved || first_) {
    if (!first_ && full_) {
      curtainAt_ = now_;
      const uint16_t c = app.screen == Screen::Run ? look(app.phase).main : app.screen == Screen::Finished ? rgb(200, 110, 230) : rgb(226, 58, 48);
      curtainColor_ = mix(c, C_INK, 150);              // toned down: a change of scene, not a flash
    }
    enterAt_ = now_;
    poseNew_ = app.screen != Screen::Splash || first_;
    act_ = 0; actEnd_ = 0; actAt_ = scene_ = 0; prop_ = 0;
    time_[0] = 0; memset(before_, 0, sizeof before_);
    keyAt_ = 0;
  }
  const int value = app.screen == Screen::PomoSetup ? (app.step == 0 ? app.cfg.work : app.step == 1 ? app.cfg.brk : app.step == 2 ? app.cfg.longBrk : app.cfg.rounds)
                  : app.screen == Screen::TimerSetup ? app.cfg.timer : app.cfg.volume;
  if (value != value_ || app.step != step_) { valueDir_ = app.step != step_ || value > value_ ? 1 : -1; valueAt_ = moved ? now_ - 1000 : now_; }
  if (app.keys != keys_ && !moved) { keyAt_ = now_ ? now_ : 1; press_ = app.lastKey; pressAt_ = now_; }
  if (app.pomodoros > pomodoros_) dotAt_ = now_ ? now_ : 1;
  if (app.ask != ask_) askAt_ = now_;
  screen_ = app.screen; starts_ = app.starts; keys_ = app.keys; value_ = value; step_ = app.step; pomodoros_ = app.pomodoros; ask_ = app.ask;
  first_ = false;
}

bool Stage::frame(const App &app, uint32_t now, bool changed) {
  const uint32_t every = app.cfg.anim == 0 ? UINT32_MAX : app.dimmed() ? DIM_MS : app.cfg.anim == 1 ? CALM_MS : FULL_MS;
  if (!changed && !first_ && now - drawn_ < every) return false;
  full_ = app.cfg.anim == 2 && !app.dimmed();
  still_ = app.cfg.anim == 0;
  last_ = first_ ? now : drawn_;
  now_ = drawn_ = now;
  notice(app);
  const bool frozen = app.screen == Screen::Run && (app.paused || app.ask != Ask::None);
  uint32_t dt = now_ - last_;
  if (dt > 250) dt = 250;
  if (!frozen && !still_) scene_ += dt;

  // Curtain: a slanted edge runs over the old picture, then uncovers the new one. No second picture needed.
  const uint32_t c = since(curtainAt_);
  const bool covering = full_ && curtainColor_ && c < COVER_MS, revealing = full_ && curtainColor_ && !covering && c < COVER_MS + REVEAL_MS;
  if (!covering) paint(app);
  if (covering || revealing) {
    const float t = covering ? smooth(c / (float)COVER_MS) : smooth((c - COVER_MS) / (float)REVEAL_MS);
    const int edge = (int)(t * (W + 90)) - 20;
    for (int y = 0; y < H; y++) {
      const int x = edge + (H - y) / 3 - 25;
      if (covering) {
        px.hline(0, y, x, curtainColor_);
        px.hline(x, y, 8, mix(curtainColor_, C_WHITE, 90)); px.hline(x + 8, y, 4, C_INK);
      } else {
        px.hline(x, y, W, curtainColor_);
        px.hline(x - 12, y, 8, mix(curtainColor_, C_INK, 110)); px.hline(x - 4, y, 4, C_INK);
      }
    }
  } else curtainColor_ = 0;
  return true;
}

void Stage::paint(const App &app) {
  px.noClip();
  switch (app.screen) {
    case Screen::Splash: splash(app); break;
    case Screen::Menu: menu(app); break;
    case Screen::PomoSetup:
    case Screen::TimerSetup: setup(app); break;
    case Screen::Run: run(app); break;
    case Screen::Finished: finished(app); break;
  }
}

// Strips of 5 rows, each only as wide as its changes: most of a frame never travels to the screen.
int Stage::changes(uint16_t *shown, Band *out) {
  int n = 0;
  for (int y = 0; y < H; y += 5) {
    int l = W, r = -1;
    for (int j = y; j < y + 5; j++) {
      const uint16_t *a = px.b + j * W;
      uint16_t *o = shown + j * W;
      if (!memcmp(a, o, W * 2)) continue;
      int x = 0; while (a[x] == o[x]) x++;
      int z = W - 1; while (a[z] == o[z]) z--;
      if (x < l) l = x;
      if (z > r) r = z;
      memcpy(o + x, a + x, (z - x + 1) * 2);
    }
    if (r >= l) out[n++] = {(int16_t)l, (int16_t)y, (int16_t)(r - l + 1), 5};
  }
  return n;
}
