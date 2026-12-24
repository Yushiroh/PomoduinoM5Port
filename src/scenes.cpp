#include "scenes.h"

namespace {
const uint16_t WHITE = 0xFFFF, INK = rgb(28, 18, 42);

uint16_t blend4(const uint16_t (&c)[4], const float (&at)[4], float t) {
  for (int i = 1; i < 4; i++) if (t < at[i]) return mix(c[i - 1], c[i], (int)(clamp01((t - at[i - 1]) / (at[i] - at[i - 1])) * 256));
  return c[3];
}

void cloud(Px &p, float x, float y, float s, uint16_t c, uint16_t shade) {
  const auto puffs = [&](float dy, uint16_t k) {
    p.ellipse(x - 9 * s, y + dy, 7 * s, 4 * s, k);
    p.ellipse(x, y - 3 * s + dy, 8 * s, 6 * s, k);
    p.ellipse(x + 9 * s, y + dy, 8 * s, 4 * s, k);
  };
  puffs(1.5f, shade);
  puffs(0, c);
}

float drift(uint32_t ms, float speed, float start, float from, float to) {   // walks from "from" to "to" and starts over
  const float span = to - from;
  return from + fmodf(start + (ms % 3600000u) * speed / 1000, span);
}

void hill(Px &p, float base, float height, float len, float shift, int bottom, uint16_t c, uint16_t edge) {
  for (int x = 0; x < W; x++) {
    const int y = (int)(base - height * (0.5f + 0.5f * sinf((x + shift) / len)));
    if (x < p.x0 || x >= p.x1) continue;
    for (int j = y; j < bottom; j++) p.dot(x, j, j < y + 2 ? edge : c);
  }
}
}  // namespace

// ------------------------------------------------------------------ props
void miniTomato(Px &p, int x, int y) {
  static const uint16_t PAL[] = {rgb(96, 20, 40), rgb(230, 60, 50), rgb(255, 160, 130), rgb(96, 190, 80)};
  static const char *const ART[] = {"....d....", "..ddddd..", ".abdbdba.", "abcbbbbba", "abcbbbbba", "abbbbbbba", ".abbbbba.", "..aaaaa.."};
  p.sprite(ART, x - 4, y - 4, PAL);
}

void laptop(Px &p, int x, int y, uint32_t ms) {          // seen from behind, x = middle, y = where it stands
  const uint16_t EDGE = rgb(44, 48, 76), LID = rgb(150, 160, 190), LID_HI = rgb(196, 206, 228), LID_LO = rgb(116, 124, 158);
  p.box(x - 19, y - 15, 38, 15, EDGE);
  p.rect(x - 18, y - 14, 36, 13, LID);
  p.hline(x - 17, y - 14, 34, LID_HI);
  p.rect(x - 18, y - 4, 36, 3, LID_LO);
  p.box(x - 22, y - 2, 44, 4, EDGE);
  p.hline(x - 21, y - 1, 42, LID_HI);
  const uint16_t lamp = mix(rgb(230, 80, 60), rgb(255, 170, 120), (int)(128 + 100 * wave(ms, 3000)));
  p.disc((float)x, (float)y - 8, 2.4f, lamp);
  p.hline(x - 1, y - 11, 3, rgb(96, 180, 80));
}

void book(Px &p, float fx, float fy, float turn) {
  const int x = (int)lroundf(fx), y = (int)lroundf(fy);
  const uint16_t COVER = rgb(52, 110, 170), COVER_INK = rgb(24, 44, 86), PAGE = rgb(252, 244, 224), LINE = rgb(176, 160, 150), FOLD = rgb(214, 200, 180);
  p.box(x - 19, y - 12, 39, 20, COVER_INK);
  p.rect(x - 18, y - 11, 37, 18, COVER);
  p.rect(x - 16, y - 13, 16, 18, PAGE);
  p.rect(x + 1, y - 13, 16, 18, PAGE);
  p.rect(x, y - 12, 1, 18, COVER_INK);
  p.rect(x - 1, y - 12, 1, 17, FOLD);
  p.rect(x + 1, y - 12, 1, 17, FOLD);
  for (int i = 0; i < 4; i++) {
    p.hline(x - 13, y - 10 + i * 4, 10 - (i * 5) % 4, LINE);
    p.hline(x + 4, y - 10 + i * 4, 10 - (i * 7) % 5, LINE);
  }
  if (turn > 0 && turn < 1) {                             // the page is a slice that narrows, then widens on the left
    const float c = cosf(turn * 3.14159f);
    const int w = (int)(16 * fabsf(c)), lift = (int)(5 * sinf(turn * 3.14159f));
    for (int i = 0; i <= w; i++) {
      const int up = w ? lift * i / w : lift;
      const int px = c > 0 ? x + 1 + i : x - 1 - i;
      p.rect(px, y - 13 - up, 1, 18, i == w ? LINE : FOLD);
    }
  }
}

void glass(Px &p, float fx, float fy, float full) {
  const int x = (int)lroundf(fx), y = (int)lroundf(fy);
  const uint16_t EDGE = rgb(40, 70, 110), CUP = rgb(206, 236, 244), JUICE = rgb(255, 170, 60), JUICE_HI = rgb(255, 208, 110);
  const uint16_t STRAW = rgb(255, 250, 240), STRIPE = rgb(80, 150, 240);              // bends over to the left, towards the mouth
  p.rect(x - 3, y - 11, 2, 7, STRAW); p.rect(x - 11, y - 11, 10, 2, STRAW); p.rect(x - 7, y - 11, 2, 2, STRIPE);
  p.box(x - 5, y - 8, 11, 14, EDGE);
  p.rect(x - 4, y - 8, 9, 13, CUP);
  const int h = (int)(1 + 10 * full);
  p.rect(x - 4, y + 5 - h, 9, h, JUICE);
  p.hline(x - 4, y + 5 - h, 9, JUICE_HI);
  p.rect(x - 3, y - 6, 1, 9, WHITE);
}

void zs(Px &p, uint32_t ms, float x, float y) {
  static const uint16_t PAL[] = {rgb(214, 226, 255)}, INKS[] = {rgb(24, 24, 66)};
  static const char *const BIG[] = {"aaaaaaa", "aaaaaaa", "....aa.", "...aa..", "..aa...", "aaaaaaa", "aaaaaaa"};
  static const char *const MID[] = {"aaaaa", "...a.", "..a..", ".a...", "aaaaa"};
  static const char *const LOW[] = {"aaa", ".a.", "aaa"};
  for (int i = 0; i < 3; i++) {
    const float t = fmodf((ms % 60000) / 4200.0f + i / 3.0f, 1);
    const int zx = (int)(x + 16 * t + 3 * sinf(t * 9 + i)), zy = (int)(y - 30 * t);
    if (t > 0.94f) continue;
    const auto put = [&](int dx, int dy, const uint16_t *pal) {
      if (t < 0.25f) p.sprite(LOW, zx + dx, zy + dy, pal);
      else if (t < 0.55f) p.sprite(MID, zx - 1 + dx, zy - 1 + dy, pal);
      else p.sprite(BIG, zx - 2 + dx, zy - 2 + dy, pal);
    };
    put(1, 1, INKS);
    put(0, 0, PAL);
  }
}

void questionMark(Px &p, float fx, float fy) {
  static const uint16_t PAL[] = {rgb(60, 40, 70), rgb(255, 246, 214), rgb(255, 206, 70)};
  static const char *const ART[] = {"..aaaaaaaaa..", ".abbbbbbbbba.", "abbbbaaabbbba", "abbbacccabbba", "abbbabbacabba", "abbbbbbacabba", "abbbbbacabbba",
                                    "abbbbbacabbba", "abbbbbbabbbba", "abbbbbacabbba", "abbbbbbabbbba", ".abbbbbbbbba.", "..aaaabbaaa..", ".....abba....", "....aba......", "....aa......."};
  p.sprite(ART, (int)lroundf(fx) - 6, (int)lroundf(fy) - 8, PAL);
}

void sweat(Px &p, float fx, float fy) {
  static const uint16_t PAL[] = {rgb(30, 80, 140), rgb(120, 206, 255), WHITE};
  static const char *const ART[] = {"..a..", "..a..", ".aba.", "acbba", "acbba", "abbba", ".aaa."};
  p.sprite(ART, (int)lroundf(fx) - 2, (int)lroundf(fy) - 3, PAL);
}

void thinking(Px &p, uint32_t ms, float fx, float fy) {   // three dots filling one after the other in a bubble
  const int x = (int)fx, y = (int)fy;
  const uint16_t EDGE = rgb(60, 50, 90), FILL = rgb(250, 248, 240);
  p.disc(x + 3, y + 12, 2.3f, EDGE); p.disc(x + 3, y + 12, 1.2f, FILL);
  p.box(x - 13, y - 7, 27, 15, EDGE);
  p.box(x - 12, y - 6, 25, 13, FILL);
  const int n = (int)(ms / 450 % 4);
  for (int i = 0; i < 3; i++) p.disc(x - 7 + i * 7, y - (i == n - 1 ? 1 : 0), i < n ? 2.2f : 1.2f, i < n ? rgb(230, 70, 60) : rgb(190, 184, 190));
}

// ------------------------------------------------------------------ work: desk, window from morning to night, a growing plant
void deskBack(Px &p, const Light &l) {
  const float t = l.prog;
  static const float AT[4] = {0, 0.35f, 0.72f, 0.95f};
  static const uint16_t TOP[4] = {rgb(76, 116, 176), rgb(46, 110, 184), rgb(64, 44, 108), rgb(12, 14, 46)};
  static const uint16_t LOW[4] = {rgb(222, 164, 132), rgb(126, 180, 206), rgb(224, 112, 82), rgb(46, 42, 98)};
  static const uint16_t WALL[4] = {rgb(94, 78, 104), rgb(90, 80, 110), rgb(84, 58, 88), rgb(46, 38, 70)};
  const uint16_t wall = blend4(WALL, AT, t), wallHi = mix(wall, WHITE, 14), wallLo = mix(wall, INK, 60);
  p.rect(0, 16, W, 76, wall);
  for (int x = 6; x < W; x += 12) p.rect(x, 16, 3, 76, wallHi);        // wallpaper
  p.rect(0, 86, W, 4, wallLo);

  // window
  const uint16_t WOOD = rgb(126, 82, 62), WOOD_HI = rgb(170, 116, 84), WOOD_INK = rgb(58, 34, 44);
  const int gx = 70, gy = 21, gw = 166, gh = 47;
  p.box(gx - 5, gy - 4, gw + 9, gh + 8, WOOD_INK);
  p.rect(gx - 4, gy - 3, gw + 7, gh + 6, WOOD);
  p.hline(gx - 4, gy - 3, gw + 7, WOOD_HI);
  p.clip(gx, gy, gw, gh);
  p.sky(gy, gh, blend4(TOP, AT, t), blend4(LOW, AT, t));
  const float dark = clamp01((t - 0.72f) / 0.2f);
  if (dark > 0) for (int i = 0; i < 26; i++) {
    const int sx = gx + (int)(rnd(i * 7 + 1) * gw), sy = gy + (int)(rnd(i * 7 + 2) * 34);
    p.dotMix(sx, sy, WHITE, (int)(dark * (150 + 80 * wave(l.ms, 2600 + i * 90, rnd(i)))));
  }
  const float s = t / 0.8f, sunX = gx + 8 + 150 * s, sunY = gy + 44 - 36 * sinf(clamp01(s) * 3.14159f);
  if (s < 1.1f) {
    p.glow(sunX, sunY + (s > 1 ? (s - 1) * 100 : 0), 15, 15, rgb(255, 214, 130), 110);
    p.disc(sunX, sunY + (s > 1 ? (s - 1) * 100 : 0), 6, rgb(255, 226, 150));
  }
  if (t > 0.8f) {
    const float my = gy + 30 - 25 * smooth((t - 0.8f) / 0.15f), mx = 153;   // in the gap above the colon
    p.glow(mx, my, 13, 13, rgb(200, 214, 255), 70);
    p.disc(mx, my, 5, rgb(238, 240, 255));
    p.dot((int)mx + 2, (int)my - 1, rgb(190, 196, 226)); p.dot((int)mx - 2, (int)my + 2, rgb(190, 196, 226));
  }
  const uint16_t mid = mix(blend4(TOP, AT, t), blend4(LOW, AT, t), 130), puff = mix(mid, WHITE, 46);
  cloud(p, drift(l.ms, 1.6f, 120, gx - 24, gx + gw + 24), gy + 13, 0.8f, puff, mix(mid, WHITE, 22));
  cloud(p, drift(l.ms, 2.4f, 20, gx - 24, gx + gw + 24), gy + 25, 0.6f, puff, mix(mid, WHITE, 22));
  // the town
  const uint16_t far = mix(mix(blend4(LOW, AT, t), INK, 90), blend4(TOP, AT, t), 60), town = mix(blend4(TOP, AT, t), INK, 150);
  for (int i = 0, x = gx - 3; x < gx + gw; i++) { const int w = 9 + (int)(rnd(i + 90) * 9), h = 11 + (int)(rnd(i + 40) * 10); p.rect(x, gy + gh - h, w, h, far); x += w + (int)(rnd(i + 7) * 5); }
  for (int i = 0, x = gx - 6; x < gx + gw; i++) {
    const int w = 11 + (int)(rnd(i + 300) * 9), h = 6 + (int)(rnd(i + 200) * 9);
    p.rect(x, gy + gh - h, w, h, town);
    for (int k = 0; k < 6; k++) {                                     // lights go on in the evening
      const float on = 0.5f + 0.4f * rnd(i * 11 + k);
      if (t > on) p.rect(x + 2 + (k % 3) * 3, gy + gh - h + 2 + k / 3 * 3, 1, 2, rgb(255, 214, 120));
    }
    x += w + 1;
  }
  p.noClip();
  p.rect(gx - 7, gy + gh + 2, gw + 13, 3, WOOD_HI);                    // sill
  p.hline(gx - 7, gy + gh + 5, gw + 13, WOOD_INK);
}

static void plant(Px &p, const Light &l, int x, int y) {               // sprout -> flower -> red tomato at the end of the round
  const uint16_t POT = rgb(204, 112, 74), POT_HI = rgb(236, 150, 104), POT_INK = rgb(82, 36, 44), STEM = rgb(92, 184, 84), G_INK = rgb(22, 66, 54), G_HI = rgb(160, 222, 104);
  const float t = l.prog, h = 3 + 19 * smooth(t / 0.75f), sway = 1.3f * wave(l.ms, 3400) * h / 20;
  const float top = y - 9 - h;
  p.curve(x, y - 8, x, y - 9 - h / 2, x + sway, top, 1.6f, 1.6f, G_INK);
  const auto leafAt = [&](float at, int side, float born) {
    const float g = outBack((t - born) / 0.08f);
    if (t <= born) return;
    const float ly = y - 9 - h * at, lx = x + sway * at, len = 8 * g;
    p.curve(lx, ly, lx + side * len * 0.6f, ly - 4 * g, lx + side * len, ly - 1, 2.2f * g, 1, G_INK);
    p.curve(lx, ly, lx + side * len * 0.6f, ly - 4 * g, lx + side * len, ly - 1, 1.3f * g, 0.3f, side < 0 ? G_HI : STEM);
  };
  leafAt(1, -1, -1); leafAt(1, 1, -1);
  leafAt(0.35f, 1, 0.2f); leafAt(0.5f, -1, 0.35f); leafAt(0.7f, 1, 0.5f);
  p.curve(x, y - 8, x, y - 9 - h / 2, x + sway, top, 0.6f, 0.6f, STEM);
  if (t > 0.6f && t < 0.78f) {
    const float g = outBack((t - 0.6f) / 0.05f);
    p.disc(x + sway, top - 1, 3.6f * g, rgb(255, 224, 90)); p.disc(x + sway, top - 1, 1.4f, rgb(230, 130, 50));
  } else if (t >= 0.78f) {
    const float r = 2 + 3 * smooth((t - 0.78f) / 0.2f);
    const uint16_t c = mix(rgb(140, 200, 80), rgb(232, 62, 50), (int)(256 * smooth((t - 0.84f) / 0.14f)));
    p.disc(x + sway, top, r + 1, rgb(80, 26, 40));
    p.disc(x + sway, top, r, c);
    p.dot((int)(x + sway - r / 2), (int)(top - r / 2), WHITE);
    p.line(x + sway - 2, top - r, x + sway + 2, top - r, 0.6f, 0.6f, STEM);
  }
  p.box(x - 8, y - 10, 17, 5, POT_INK); p.rect(x - 7, y - 9, 15, 3, POT_HI);
  p.box(x - 6, y - 6, 13, 7, POT_INK); p.rect(x - 5, y - 6, 11, 6, POT); p.rect(x - 4, y - 5, 2, 4, POT_HI);
}

void deskFront(Px &p, const Light &l) {
  const uint16_t WOOD = rgb(160, 104, 72), WOOD_HI = rgb(204, 146, 98), WOOD_LO = rgb(110, 66, 56), GRAIN = rgb(142, 90, 64);
  p.hline(0, 89, W, rgb(58, 34, 44));
  p.rect(0, 90, W, 2, WOOD_HI);
  p.rect(0, 92, W, 12, WOOD);
  for (int i = 0; i < 9; i++) p.hline((int)(rnd(i + 60) * 230), 94 + i % 4 * 3, 14 + (int)(rnd(i + 70) * 26), GRAIN);
  p.rect(0, 104, W, GROUND - 104, WOOD_LO);
  // mug with steam
  const int mx = 78, my = 98;
  const uint16_t CUP = rgb(240, 236, 226), CUP_LO = rgb(196, 188, 190), EDGE = rgb(60, 44, 66);
  p.box(mx + 4, my - 8, 6, 7, EDGE); p.rect(mx + 5, my - 6, 3, 3, WOOD);
  p.box(mx - 6, my - 11, 12, 13, EDGE); p.rect(mx - 5, my - 10, 10, 11, CUP); p.rect(mx + 2, my - 9, 3, 10, CUP_LO);
  p.rect(mx - 4, my - 10, 8, 2, rgb(110, 60, 50)); p.rect(mx - 4, my - 5, 5, 2, rgb(228, 70, 60));
  for (int i = 0; i < 12; i++) {
    const float yy = my - 13 - i, xx = mx - 1 + 2 * sinf(i * 0.55f - (l.ms % 100000) / 520.0f);
    p.dotMix((int)lroundf(xx), (int)yy, WHITE, 150 - i * 11);
    p.dotMix((int)lroundf(xx) + 1, (int)yy, WHITE, 80 - i * 6);
  }
  plant(p, l, 222, 101);
}

// ------------------------------------------------------------------ break: a garden; the flowers open one by one
void gardenBack(Px &p, const Light &l) {
  p.sky(16, 80, rgb(40, 112, 176), rgb(142, 204, 206));
  const float sx = 22, sy = 33;                                        // sun with slowly turning rays
  p.glow(sx, sy, 24, 22, rgb(255, 236, 170), 90);
  for (int i = 0; i < 8; i++) {
    const float a = i * 0.7854f + (l.ms % 62832u) / 10000.0f, r = 13 + wave(l.ms, 2400, i / 8.0f);
    p.line(sx + 10 * cosf(a), sy + 10 * sinf(a), sx + r * cosf(a), sy + r * sinf(a), 0.8f, 0.8f, rgb(255, 224, 120));
  }
  p.disc(sx, sy, 7.5f, rgb(255, 206, 84)); p.disc(sx - 1, sy - 1, 5.5f, rgb(255, 230, 140));
  const uint16_t C1 = rgb(150, 200, 220), C2 = rgb(112, 172, 204);
  cloud(p, drift(l.ms, 3, 60, -30, 270), 30, 1.1f, C1, C2);
  cloud(p, drift(l.ms, 4.5f, 210, -30, 270), 52, 0.9f, C1, C2);
  cloud(p, drift(l.ms, 2.2f, 160, -30, 270), 66, 0.7f, C1, C2);
  hill(p, 88, 14, 26, 40, 100, rgb(70, 150, 122), rgb(92, 172, 138));
  hill(p, 94, 11, 37, 150, 106, rgb(58, 138, 92), rgb(86, 168, 104));
  p.rect(0, 95, W, GROUND - 95, rgb(66, 146, 74));
  p.rect(0, 95, W, 1, rgb(116, 190, 92));
  // picnic blanket, narrower at the back
  for (int y = 0; y < 13; y++) {
    const float half = 24 + y * 0.9f;
    for (int x = (int)-half; x <= (int)half; x++) {
      const int col = (int)floorf((x / half) * 5 + 50), row = y < 3 ? 0 : y < 7 ? 1 : y < 12 ? 2 : 3;
      p.dot(36 + x, 96 + y, row == 3 ? rgb(140, 44, 70) : (col + row) & 1 ? rgb(236, 96, 96) : rgb(252, 240, 226));
    }
  }
}

void gardenFront(Px &p, const Light &l) {
  for (int i = 0; i < 26; i++) {                                       // grass bending in the wind
    const float x = 76 + i * 6.4f + rnd(i) * 3, y = 100 + (int)(rnd(i + 5) * 14), b = 2 * wave(l.ms, 2800, x / 200);
    p.line(x, y, x + b, y - 5, 0.5f, 0.3f, rgb(106, 184, 86));
    p.line(x + 2, y, x + 3 + b, y - 3, 0.5f, 0.3f, rgb(46, 116, 66));
  }
  static const uint16_t PETAL[4] = {rgb(255, 150, 170), rgb(255, 238, 240), rgb(255, 206, 90), rgb(206, 160, 255)};
  const int N = 7;
  for (int i = 0; i < N; i++) {
    const float open = outBack((l.prog * (N + 0.4f) - i) / 0.35f), x = 90 + i * 21 + rnd(i + 31) * 8, y = 106 - rnd(i + 12) * 4;
    const float b = 1.6f * wave(l.ms, 2800, x / 200), fy = y - 10;
    p.curve(x, y, x, y - 5, x + b, fy, 0.7f, 0.7f, rgb(36, 104, 62));
    p.line(x, y - 3, x + 3, y - 5, 0.8f, 0.4f, rgb(110, 190, 90));
    if (open <= 0.05f) { p.disc(x + b, fy, 1.5f, rgb(120, 196, 100)); continue; }
    for (int k = 0; k < 5; k++) p.disc(x + b + 2.7f * open * cosf(k * 1.2566f - 1.57f), fy + 2.7f * open * sinf(k * 1.2566f - 1.57f), 1.5f * open, PETAL[i & 3]);
    p.disc(x + b, fy, 1.1f, i & 3 ? rgb(240, 150, 60) : rgb(255, 236, 130));
  }
}

void gardenAir(Px &p, const Light &l) {
  for (int i = 0; i < 5; i++) {                                        // leaves on the wind
    const float t = fmodf((l.ms % 600000) / (7800.0f + i * 900) + rnd(i + 80), 1), x = 250 - 280 * t, y = 20 + 80 * t * (0.5f + rnd(i + 3) * 0.5f) + 5 * sinf(t * 20 + i);
    const float a = t * 24 + i;
    p.line(x - 2.5f * cosf(a), y - 1.6f * sinf(a), x + 2.5f * cosf(a), y + 1.6f * sinf(a), 1.2f, 0.5f, i & 1 ? rgb(170, 214, 96) : rgb(240, 190, 90));
  }
  const float u = (l.ms % 251327u) / 1000.0f, bx = 128 + 56 * sinf(u * 0.55f), by = 92 + 7 * sinf(u * 1.3f) + 2 * sinf(u * 6);   // butterfly
  const float flap = 1 + 2.6f * fabsf(sinf(u * 9));
  p.ellipse(bx - flap, by - 1.5f, flap, 2.4f, rgb(255, 170, 70)); p.ellipse(bx + flap, by - 1.5f, flap, 2.4f, rgb(255, 170, 70));
  p.ellipse(bx - flap * 0.8f, by + 1.6f, flap * 0.7f, 1.5f, rgb(240, 120, 60)); p.ellipse(bx + flap * 0.8f, by + 1.6f, flap * 0.7f, 1.5f, rgb(240, 120, 60));
  p.rect((int)bx, (int)by - 3, 1, 6, INK);
}

// ------------------------------------------------------------------ long break: a hill under the stars
void nightBack(Px &p, const Light &l) {
  p.sky(16, 80, rgb(10, 12, 42), rgb(62, 52, 118));
  for (int i = 0; i < 58; i++) {
    const int x = (int)(rnd(i * 3 + 500) * W), y = 17 + (int)(rnd(i * 3 + 501) * 62);
    const int a = (int)(130 + 110 * wave(l.ms, 2200 + (i % 9) * 340, rnd(i + 900)));
    const uint16_t c = i % 5 == 0 ? rgb(255, 230, 170) : rgb(214, 226, 255);
    p.dotMix(x, y, c, a);
    if (i % 11 == 0) { p.dotMix(x - 1, y, c, a / 2); p.dotMix(x + 1, y, c, a / 2); p.dotMix(x, y - 1, c, a / 2); p.dotMix(x, y + 1, c, a / 2); }
  }
  const float mx = 15 + 12 * l.prog, my = 31;                          // the moon wanders with the break
  p.glow(mx, my, 22, 20, rgb(196, 208, 255), 60);
  p.disc(mx, my, 9.5f, rgb(212, 214, 236)); p.disc(mx - 1, my - 1, 8, rgb(246, 244, 232));
  p.disc(mx + 3, my + 2, 2, rgb(218, 216, 214)); p.disc(mx - 3, my + 4, 1.3f, rgb(218, 216, 214)); p.disc(mx - 2, my - 4, 1.5f, rgb(218, 216, 214));
  hill(p, 92, 18, 30, 20, 112, rgb(34, 38, 90), rgb(48, 52, 112));
  hill(p, 102, 9, 44, 90, GROUND, rgb(24, 40, 78), rgb(44, 76, 108));
}

void nightFront(Px &p, const Light &l) {
  p.rect(0, 101, W, GROUND - 101, rgb(18, 34, 64));
  for (int i = 0; i < 40; i++) {
    const float x = i * 6.1f + rnd(i) * 4, b = 1.2f * wave(l.ms, 4200, x / 240);
    p.line(x, 103, x + b, 98 + rnd(i + 9) * 3, 0.6f, 0.3f, i % 3 ? rgb(28, 54, 86) : rgb(44, 78, 104));
  }
  for (int i = 0; i < 7; i++) {                                        // fireflies
    const float u = (l.ms % 628318u) / 1000.0f, x = 84 + i * 23 + 9 * sinf(u * (0.3f + 0.05f * i) + i), y = 95 + 9 * sinf(u * (0.42f + 0.04f * i) + i * 2);
    const float g = 0.5f + 0.5f * wave(l.ms, 2600 + i * 310, rnd(i));
    p.glow(x, y, 5, 5, rgb(210, 240, 110), (int)(110 * g));
    if (g > 0.25f) p.dot((int)x, (int)y, rgb(250, 255, 190));
  }
}

void nightAir(Px &p, const Light &l) {                                 // a shooting star now and then
  const uint32_t slot = l.ms / 7000; const float t = (l.ms % 7000) / 700.0f;
  if (t < 1 && slot) {
    const float x = 90 + rnd(slot) * 110 + 60 * t, y = 20 + rnd(slot + 5) * 20 + 22 * t;
    for (int i = 0; i < 16; i++) p.dotMix((int)(x - i), (int)(y - i * 0.37f), WHITE, (int)((16 - i) * 15 * (1 - t * t)));
  }
}

// ------------------------------------------------------------------ timer: evening in the desert, the hourglass runs with the time
void desertBack(Px &p, const Light &l) {
  p.sky(16, 76, rgb(66, 34, 92), rgb(236, 128, 76));
  const float sy = 74 + 10 * l.prog;
  p.glow(112, sy, 40, 34, rgb(255, 190, 110), 90);
  p.disc(112, sy, 19, rgb(255, 178, 92)); p.disc(112, sy, 16, rgb(255, 206, 120));
  const uint16_t C1 = rgb(150, 74, 104), C2 = rgb(116, 56, 98);
  cloud(p, drift(l.ms, 2, 200, -30, 270), 29, 1, C1, C2);
  cloud(p, drift(l.ms, 1.4f, 90, -30, 270), 50, 0.8f, C1, C2);
  hill(p, 92, 10, 33, 60, 110, rgb(176, 84, 74), rgb(226, 128, 88));
  hill(p, 99, 10, 48, 190, GROUND, rgb(150, 66, 72), rgb(210, 110, 82));
  const uint16_t CAC = rgb(70, 74, 82), CAC_HI = rgb(104, 104, 92);   // cactus
  p.line(76, 101, 76, 78, 2.4f, 2.4f, CAC); p.curve(76, 91, 69, 92, 69, 85, 1.5f, 1.5f, CAC); p.curve(76, 87, 83, 88, 83, 81, 1.5f, 1.5f, CAC);
  p.rect(75, 79, 1, 20, CAC_HI);
}

void desertFront(Px &p, const Light &l) {
  p.rect(0, 100, W, GROUND - 100, rgb(196, 104, 78));
  p.hline(0, 100, W, rgb(240, 156, 104));
  for (int i = 0; i < 14; i++) p.hline((int)(rnd(i + 8) * 230), 102 + (int)(rnd(i + 18) * 6), 6 + i % 7, rgb(170, 84, 72));
  // hourglass
  const int x = 222, y = 72;                                           // top
  const uint16_t WOOD = rgb(122, 66, 56), WOOD_HI = rgb(188, 116, 76), EDGE = rgb(52, 24, 44), GLASS = rgb(196, 226, 232), SAND = rgb(255, 206, 100), SAND_LO = rgb(232, 168, 74);
  p.box(x - 12, y - 4, 25, 5, EDGE); p.rect(x - 11, y - 3, 23, 3, WOOD); p.hline(x - 11, y - 3, 23, WOOD_HI);
  p.box(x - 12, y + 31, 25, 5, EDGE); p.rect(x - 11, y + 32, 23, 3, WOOD); p.hline(x - 11, y + 32, 23, WOOD_HI);
  const float left = 1 - l.prog;
  for (int j = 0; j < 30; j++) {
    const float d = fabsf(j - 14.5f) / 14.5f;
    const int w = (int)(1.5f + 8 * sqrtf(clamp01(d * 1.15f)));
    p.hline(x - w - 1, y + 1 + j, 2 * w + 3, EDGE);
    p.hline(x - w, y + 1 + j, 2 * w + 1, mix(GLASS, rgb(90, 60, 110), 90));
    const bool upper = j < 15;
    if (upper ? j >= 14 - (int)(12 * left) && left > 0.004f : j >= 29 - (int)(12 * l.prog)) {
      p.hline(x - w, y + 1 + j, 2 * w + 1, SAND); p.hline(x + w - 1, y + 1 + j, 2, SAND_LO);
    }
    if (d > 0.4f) p.dot(x - w + 1, y + 1 + j, WHITE);
  }
  if (left > 0.004f) for (int j = 15; j < 30; j++) if ((j + l.ms / 70) % 3) p.dot(x, y + 1 + j, SAND);
}

void desertAir(Px &p, const Light &l) {
  for (int i = 0; i < 3; i++) {                                        // birds going home
    const float x = 262 - drift(l.ms, 9, 40 + i * 13, 0, 290), y = 68 + i * 4 + 2 * wave(l.ms, 3000, i * 0.3f), f = 2 * wave(l.ms, 700, i * 0.2f);
    p.line(x - 4, y - f, x, y, 0.4f, 0.4f, INK); p.line(x, y, x + 4, y - f, 0.4f, 0.4f, INK);
  }
}

// ------------------------------------------------------------------ party and menus
void partyBack(Px &p, const Light &l, uint16_t a, uint16_t b) {
  p.rect(0, 16, W, GROUND - 16, a);
  const float s = l.full ? (l.ms % 5200) / 2600.0f : 0;                // rings growing out from the mascot
  p.clip(0, 16, W, GROUND - 16);
  for (int i = 5; i >= -1; i--) p.ellipse(44, 88, (i + s) * 44, (i + s) * 36, mix(i & 1 ? b : a, a, (int)(256 * clamp01((i + s) / 5.5f))));
  p.noClip();
  p.rect(0, 108, W, GROUND - 108, mix(a, INK, 110)); p.hline(0, 108, W, mix(b, WHITE, 60));
}

void confetti(Px &p, uint32_t ms) {
  static const uint16_t C[6] = {rgb(255, 90, 90), rgb(255, 214, 80), rgb(90, 210, 120), rgb(90, 180, 255), rgb(240, 140, 255), rgb(255, 160, 70)};
  p.clip(0, 16, W, GROUND - 16);
  for (int i = 0; i < 44; i++) {
    const float speed = 26 + 30 * rnd(i + 11), start = rnd(i + 77) * 130, y0 = ms / 1000.0f * speed - start;
    if (y0 < 0) continue;
    const float y = 12 + fmodf(y0, 118), x = rnd(i + 5) * W + 7 * sinf(y / 13 + i), a = y / 5 + i;
    const int w = 2 + (int)(2.6f * fabsf(cosf(a))), h = 2 + (int)(2.6f * fabsf(sinf(a)));
    p.rect((int)x, (int)y, w, h, C[i % 6]);
  }
  p.noClip();
}

void dotsBack(Px &p, uint32_t ms, uint16_t ground, uint16_t dot) {
  p.rect(0, 16, W, GROUND - 16, ground);
  p.clip(0, 16, W, GROUND - 16);
  const float s = (ms % 9600) / 9600.0f * 48;                          // one tile, so it never jumps
  for (int j = -1; j < 5; j++) for (int i = -1; i < 11; i++) p.disc(i * 24 + (j & 1) * 12 + s / 2, 16 + j * 24 + s, 6, dot);
  p.noClip();
}
