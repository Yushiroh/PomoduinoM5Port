// A small pixel painter that writes straight into the 240x135 picture: fast enough to redraw a whole scene every
// frame, and the same on the Cardputer and in the browser. Letters still come from M5GFX (see screens.cpp).
#pragma once
#include <math.h>
#include <stdint.h>

const int W = 240, H = 135;

constexpr uint16_t rgb(int r, int g, int b) { return (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3); }
inline uint16_t swap16(uint16_t c) { return (uint16_t)(c << 8 | c >> 8); }

inline uint16_t mix(uint16_t a, uint16_t b, int t256) {            // 0 = a, 256 = b
  const int u = t256 < 0 ? 0 : t256 > 256 ? 256 : t256, v = 256 - u;
  const int r = ((a >> 11) * v + (b >> 11) * u) >> 8, g = ((a >> 5 & 63) * v + (b >> 5 & 63) * u) >> 8, l = ((a & 31) * v + (b & 31) * u) >> 8;
  return (uint16_t)(r << 11 | g << 5 | l);
}

// ---- motion helpers
inline float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
inline float between(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float t) { t = clamp01(t); return t * t * (3 - 2 * t); }
inline float outBack(float t) { t = clamp01(t) - 1; return 1 + t * t * (2.7f * t + 1.7f); }          // goes a bit too far, comes back
inline float bump(float t) { return t <= 0 || t >= 1 ? 0 : sinf(t * 3.14159f); }                       // 0 -> 1 -> 0
inline float wave(uint32_t ms, float period, float shift = 0) { return sinf(((ms % (uint32_t)period) / period + shift) * 6.28318f); }
inline uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x45d9f3bu; x ^= x >> 16; x *= 0x45d9f3bu; x ^= x >> 16; return x; }
inline float rnd(uint32_t seed) { return (hash(seed) & 0xFFFF) / 65536.0f; }                            // 0..1, always the same for a seed

class Px {
 public:
  explicit Px(uint16_t *buffer) : b(buffer) {}
  uint16_t *b;                                                     // rows of 240, high byte first
  int x0 = 0, y0 = 0, x1 = W, y1 = H;                              // clip
  void clip(int x, int y, int w, int h);
  void noClip() { x0 = y0 = 0; x1 = W; y1 = H; }

  void dot(int x, int y, uint16_t c) { if (x >= x0 && x < x1 && y >= y0 && y < y1) b[y * W + x] = swap16(c); }
  void dotMix(int x, int y, uint16_t c, int t256);
  void hline(int x, int y, int w, uint16_t c);
  void rect(int x, int y, int w, int h, uint16_t c) { for (int i = 0; i < h; i++) hline(x, y + i, w, c); }
  void box(int x, int y, int w, int h, uint16_t c);                // rect with its corners cut off by a pixel
  void tint(int x, int y, int w, int h, uint16_t c, int t256);     // see-through rect
  void ellipse(float cx, float cy, float rx, float ry, uint16_t c);
  void disc(float cx, float cy, float r, uint16_t c);              // small ones come from a table: arms and leaves are made of them
  void glow(float cx, float cy, float rx, float ry, uint16_t c, int t256);   // soft: fades out in three steps
  void line(float ax, float ay, float bx, float by, float ra, float rb, uint16_t c);       // round ends, changing width
  void curve(float ax, float ay, float mx, float my, float bx, float by, float ra, float rb, uint16_t c);
  void sky(int y, int h, uint16_t top, uint16_t bottom);           // dithered, so it looks painted in few colours
  template <int N> void sprite(const char *const (&rows)[N], int x, int y, const uint16_t *pal, bool mirror = false) { art(rows, N, x, y, pal, mirror); }
  void art(const char *const *rows, int n, int x, int y, const uint16_t *pal, bool mirror);   // 'a' = pal[0] ..., '.' = empty
};
