#include "mascot.h"

namespace {
const uint16_t INK = rgb(66, 16, 36), RED = rgb(226, 58, 48), LIGHT = rgb(246, 100, 70), SHADE = rgb(186, 36, 50),
               DEEP = rgb(146, 24, 48), SPEC = rgb(255, 196, 168), BLUSH = rgb(255, 136, 112);
const uint16_t LEAF = rgb(86, 178, 74), LEAF_HI = rgb(150, 216, 92), LEAF_INK = rgb(20, 66, 52);
const uint16_t FACE[] = {INK, rgb(255, 255, 255), rgb(140, 60, 80), rgb(214, 52, 74), rgb(255, 150, 150)};   // a ink, b white, c soft, d mouth, e tongue

const char *const EYE_OPEN[] = {".aaa.", "abbaa", "abbaa", "aaaaa", "aaaaa", "aaaca", ".aaa."};
const char *const EYE_WIDE[] = {"..aaa..", ".abbaa.", "aabbaaa", "aabbaaa", "aaaaaaa", "aaaaaca", ".aaaca.", "..aaa.."};
const char *const EYE_SHUT[] = {"a...a", "aaaaa", ".aaa."};
const char *const EYE_HAPPY[] = {"..aaa..", ".aaaaa.", "aa...aa", "a.....a"};
const char *const EYE_SLEEP[] = {"a.....a", "aa...aa", ".aaaaa.", "..aaa.."};
const char *const EYE_FOCUS[] = {".aaa.", "abbaa", "aaaaa", "aaaca", ".aaa."};

const char *const M_SMILE[] = {"a.....a", "aa...aa", ".aaaaa."};
const char *const M_OPEN[] = {"aaaaaaaaa", "addddddda", "addddddda", ".adeeeda.", "..aaaaa.."};
const char *const M_SMALL[] = {"a...a", ".aaa."};
const char *const M_FLAT[] = {"aaaaa"};
const char *const M_WAVY[] = {".aa...aa.", "a..a.a..a", "....a...."};
const char *const M_SIP[] = {".aa.", "adda", ".aa."};
const char *const M_YAWN[] = {"..aaa..", ".addda.", "addddda", "addddda", "adeeeda", ".aaaaa."};

template <int N> void centred(Px &p, const char *const (&rows)[N], float x, float y, bool mirror = false) {
  int w = 0; while (rows[0][w]) w++;
  p.sprite(rows, (int)lroundf(x - (w - 1) / 2.0f), (int)lroundf(y - (N - 1) / 2.0f), FACE, mirror);
}

void eye(Px &p, Eyes e, float x, float y) {
  switch (e) {
    case Eyes::Open: centred(p, EYE_OPEN, x, y); break;
    case Eyes::Wide: centred(p, EYE_WIDE, x, y); break;
    case Eyes::Shut: centred(p, EYE_SHUT, x, y + 1); break;
    case Eyes::Happy: centred(p, EYE_HAPPY, x, y); break;
    case Eyes::Sleep: centred(p, EYE_SLEEP, x, y + 1); break;
    case Eyes::Focus: centred(p, EYE_FOCUS, x, y + 1); break;
  }
}

void leaf(Px &p, float x, float y, float dx, float dy, bool ink) {   // from the middle outwards, bent like a star's arm
  const float mx = x + dx * 0.55f, my = y + dy * 0.35f - 2;
  if (ink) p.curve(x, y, mx, my, x + dx, y + dy, 3.4f, 1.5f, LEAF_INK);
  else {
    p.curve(x, y, mx, my, x + dx, y + dy, 2.4f, 0.4f, LEAF);
    p.curve(x, y - 1, mx, my - 1, x + dx * 0.7f, y + dy * 0.6f - 1, 0.6f, 0.3f, LEAF_HI);
  }
}
}  // namespace

void Pose::follow(const Pose &to, float k) {
  const auto go = [k](float &a, float b) { a += (b - a) * k; };
  x = to.x; y = to.y;                    // the caller moves these itself
  go(wide, to.wide); go(tall, to.tall); go(lean, to.lean); go(hop, to.hop);
  go(lx, to.lx); go(ly, to.ly); go(rx, to.rx); go(ry, to.ry);
  go(footL, to.footL); go(footR, to.footR); go(leaf, to.leaf); go(worry, to.worry);
  go(lookX, to.lookX); go(lookY, to.lookY);
  eyes = to.eyes; mouth = to.mouth; cap = to.cap; feet = to.feet; blush = to.blush;
}

float Pose::midY() const { return y - (feet ? 3 : 0) - POM_RY * tall - hop; }

void drawPom(Px &p, const Pose &s) {
  const float a = POM_RX * s.wide, h = POM_RY * s.tall, cx = s.x, cy = s.midY();

  if (s.feet) for (int side = -1; side <= 1; side += 2) {
    const float fy = s.y - 2 - (side < 0 ? s.footL : s.footR) - s.hop, fx = cx + side * 9 * s.wide;
    p.ellipse(fx + side, fy, 6, 3.4f, INK);
    p.ellipse(fx + side, fy - 0.5f, 5, 2.2f, SHADE);
  }

  // body: one row after the other, light from the upper left in five flat colours
  const int top = (int)ceilf(cy - h), bottom = (int)floorf(cy + h);
  for (int y = top; y <= bottom; y++) {
    const float v = (y - cy) / (h + 0.4f), m = fabsf(v);
    const float w = a * powf(1 - powf(m, 2.3f), 0.46f);            // rounder than an ellipse, like a ripe tomato
    const float mid = cx - s.lean * (y - s.y);
    const int l = (int)lroundf(mid - w), r = (int)lroundf(mid + w);
    // the outline is as thick as the edge is flat
    const float m2 = fabsf((y + (v > 0 ? 1.0f : -1.0f) - cy) / (h + 0.4f));
    const float w2 = m2 >= 1 ? 0 : a * powf(1 - powf(m2, 2.3f), 0.46f);
    const int edge = m2 >= 1 ? 999 : (int)fmaxf(1, ceilf(w - w2));
    for (int x = l; x <= r; x++) {
      if (x - l < edge || r - x < edge) { p.dot(x, y, INK); continue; }
      const float u = (x - mid) / a;
      const float dl = (u + 0.28f) * (u + 0.28f) + (v + 0.34f) * (v + 0.34f), dd = (u + 0.16f) * (u + 0.16f) + (v + 0.2f) * (v + 0.2f);
      uint16_t c = RED;
      if (dl < 0.22f) c = LIGHT;
      else if (dd > 1.12f) c = DEEP;
      else if (dd > 0.74f) c = SHADE;
      p.dot(x, y, c);
    }
  }
  const float top2 = cy - h, lean = s.lean * (s.y - top2);
  // shine
  p.ellipse(cx - a * 0.6f + lean * 0.8f, cy - h * 0.42f, 2.6f, 1.7f, SPEC);
  p.dot((int)lroundf(cx - a * 0.72f + lean * 0.6f), (int)lroundf(cy - h * 0.1f), SPEC);

  // leaves and stem, or the nightcap
  const float lx = cx + lean, ly = top2 + 2;
  if (!s.cap) {
    const float up = s.leaf * 5;
    const float D[5][2] = {{-17, 5 - up}, {17, 5 - up}, {-9, 9 - up * 0.6f}, {9, 9 - up * 0.6f}, {0, 8 - up * 0.3f}};
    for (int i = 0; i < 5; i++) leaf(p, lx, ly, D[i][0], D[i][1], true);
    p.curve(lx, ly, lx, ly - 5, lx + 4, ly - 8, 2.2f, 2.4f, LEAF_INK);
    for (int i = 0; i < 5; i++) leaf(p, lx, ly, D[i][0], D[i][1], false);
    p.curve(lx, ly, lx, ly - 5, lx + 4, ly - 8, 1.2f, 1.3f, LEAF);
    p.dot((int)lroundf(lx), (int)lroundf(ly - 4), LEAF_HI);
  } else {
    const uint16_t CAP = rgb(88, 112, 214), CAP_D = rgb(60, 76, 164), CAP_INK = rgb(28, 30, 78), FUR = rgb(238, 240, 255);
    const float tipX = lx + 24, tipY = ly + 5 - s.leaf * 3;
    p.curve(lx, ly - 5, lx + 8, ly - 18, tipX, tipY, 10.5f, 2.8f, CAP_INK);
    p.rect((int)lx - 10, (int)ly - 5, 22, 7, CAP_INK);
    p.curve(lx, ly - 5, lx + 8, ly - 18, tipX, tipY, 9.5f, 1.8f, CAP);
    p.rect((int)lx - 9, (int)ly - 5, 20, 7, CAP);
    p.curve(lx + 7, ly - 2, lx + 13, ly - 11, tipX - 1, tipY - 1, 1.8f, 1, CAP_D);
    p.disc(tipX, tipY + 2, 4.4f, CAP_INK);
    p.disc(tipX, tipY + 2, 3.4f, FUR);
    p.line(lx - 14, ly + 4, lx + 14, ly + 4, 3.6f, 3.6f, CAP_INK);
    p.line(lx - 14, ly + 4, lx + 14, ly + 4, 2.6f, 2.6f, FUR);
  }

  // face
  const float fx = cx + s.lookX + s.lean * POM_RY, fy = cy + 4 + s.lookY;
  if (s.blush) for (int side = -1; side <= 1; side += 2) {
    const int bx = (int)lroundf(fx + side * 14), by = (int)lroundf(fy + 5);
    p.hline(bx - 2, by - 1, 4, BLUSH); p.hline(bx - 3, by, 6, BLUSH); p.hline(bx - 2, by + 1, 4, BLUSH);
  }
  eye(p, s.eyes, fx - 8, fy);
  eye(p, s.eyes, fx + 8, fy);
  if (s.worry > 0.3f) for (int side = -1; side <= 1; side += 2)
    p.line(fx + side * 11, fy - 6, fx + side * 6, fy - 6 - 3 * s.worry, 0.5f, 0.5f, INK);
  const float my = fy + 6;
  switch (s.mouth) {
    case Mouth::Smile: centred(p, M_SMILE, fx, my); break;
    case Mouth::Open: centred(p, M_OPEN, fx, my + 1); break;
    case Mouth::Small: centred(p, M_SMALL, fx, my); break;
    case Mouth::Flat: centred(p, M_FLAT, fx, my); break;
    case Mouth::Wavy: centred(p, M_WAVY, fx, my); break;
    case Mouth::Sip: centred(p, M_SIP, fx, my); break;
    case Mouth::Yawn: centred(p, M_YAWN, fx, my + 1); break;
  }
}

void drawArms(Px &p, const Pose &s) {
  const float cy = s.midY(), a = POM_RX * s.wide;
  for (int side = -1; side <= 1; side += 2) {
    const float hx = s.x + (side < 0 ? s.lx : s.rx), hy = cy + (side < 0 ? s.ly : s.ry);
    const float sx = s.x + side * (a - 2) + s.lean * POM_RY, sy = cy + 4;
    const float ex = (sx + hx) / 2 + side * 5, ey = (sy + hy) / 2 + 2;                 // elbow points outwards
    p.curve(sx, sy, ex, ey, hx, hy, 2.5f, 2.5f, INK);
    p.disc(hx, hy, 4.2f, INK);
    p.curve(sx - side, sy, ex, ey, hx, hy, 1.4f, 1.4f, SHADE);
    p.disc(hx, hy, 3.1f, RED);
    p.dot((int)lroundf(hx - 1), (int)lroundf(hy - 1), LIGHT);
  }
}
