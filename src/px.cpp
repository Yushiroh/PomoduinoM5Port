#include "px.h"
#include <string.h>

void Px::clip(int x, int y, int w, int h) {
  x0 = x < 0 ? 0 : x; y0 = y < 0 ? 0 : y;
  x1 = x + w > W ? W : x + w; y1 = y + h > H ? H : y + h;
}

void Px::dotMix(int x, int y, uint16_t c, int t256) {
  if (x < x0 || x >= x1 || y < y0 || y >= y1) return;
  uint16_t &p = b[y * W + x];
  p = swap16(mix(swap16(p), c, t256));
}

void Px::hline(int x, int y, int w, uint16_t c) {
  if (y < y0 || y >= y1) return;
  if (x < x0) { w -= x0 - x; x = x0; }
  if (x + w > x1) w = x1 - x;
  if (w <= 0) return;
  c = swap16(c);
  uint16_t *p = b + y * W + x, *e = p + w;
  if (w >= 8) {                                                    // two pixels at a time
    if ((uintptr_t)p & 2) *p++ = c;
    uint32_t two;
    uint16_t pair[2] = {c, c};
    memcpy(&two, pair, 4);
    for (; p + 2 <= e; p += 2) memcpy(__builtin_assume_aligned(p, 4), &two, 4);
  }
  while (p < e) *p++ = c;
}

void Px::box(int x, int y, int w, int h, uint16_t c) {
  hline(x + 1, y, w - 2, c);
  rect(x, y + 1, w, h - 2, c);
  hline(x + 1, y + h - 1, w - 2, c);
}

void Px::tint(int x, int y, int w, int h, uint16_t c, int t256) {
  for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) dotMix(i, j, c, t256);
}

void Px::ellipse(float cx, float cy, float rx, float ry, uint16_t c) {
  if (rx <= 0 || ry <= 0) return;
  const int a = (int)ceilf(cy - ry), z = (int)floorf(cy + ry);
  for (int y = a; y <= z; y++) {
    const float v = (y - cy) / (ry + 0.2f), k = 1 - v * v;
    if (k <= 0) continue;
    const float w = rx * sqrtf(k);
    const int l = (int)ceilf(cx - w), r = (int)floorf(cx + w);
    hline(l, y, r - l + 1, c);
  }
}

void Px::disc(float cx, float cy, float r, uint16_t c) {
  static int8_t half[64][16];                                      // [radius in eighths][rows from the middle] = half width, -1 = none
  static bool ready = false;
  if (!ready) {
    for (int k = 0; k < 64; k++) for (int d = 0; d < 16; d++) {
      const float q = k / 8.0f + 0.2f, w = q * q - d * d;
      half[k][d] = w < 0 ? -1 : (int8_t)(sqrtf(w) * (k / 8.0f) / q + 0.12f);
    }
    ready = true;
  }
  const int k = (int)(r * 8 + 0.5f);
  if (k <= 0) return;
  if (k >= 64) { ellipse(cx, cy, r, r, c); return; }
  const int x = (int)(cx + 1000.5f) - 1000, y = (int)(cy + 1000.5f) - 1000;
  if (x + 8 < x0 || x - 8 >= x1 || y + 8 < y0 || y - 8 >= y1) return;
  const int8_t *h = half[k];
  for (int d = 0; d < 16 && h[d] >= 0; d++) {
    hline(x - h[d], y - d, 2 * h[d] + 1, c);
    if (d) hline(x - h[d], y + d, 2 * h[d] + 1, c);
  }
}

void Px::glow(float cx, float cy, float rx, float ry, uint16_t c, int t256) {
  const int t2 = t256 * 2 / 3, t3 = t256 / 3;
  const float iy = 1 / ry, ix2 = 1 / (rx * rx);
  for (int y = (int)(cy - ry); y <= (int)(cy + ry); y++) {
    const float v = (y - cy) * iy, k = 1 - v * v;
    if (k <= 0) continue;
    const int w = (int)(rx * sqrtf(k));
    for (int x = (int)cx - w; x <= (int)cx + w; x++) {
      const float u = x - cx, d = u * u * ix2 + v * v;
      dotMix(x, y, c, d < 0.3f ? t256 : d < 0.62f ? t2 : t3);
    }
  }
}

void Px::line(float ax, float ay, float bx, float by, float ra, float rb, uint16_t c) {
  curve(ax, ay, (ax + bx) / 2, (ay + by) / 2, bx, by, ra, rb, c);
}

void Px::curve(float ax, float ay, float mx, float my, float bx, float by, float ra, float rb, uint16_t c) {
  const float len = fabsf(mx - ax) + fabsf(my - ay) + fabsf(bx - mx) + fabsf(by - my);
  const int n = (int)(len / fmaxf(1, 0.7f * fminf(ra, rb))) + 1;
  for (int i = 0; i <= n; i++) {
    const float t = (float)i / n, u = 1 - t;
    disc(u * u * ax + 2 * u * t * mx + t * t * bx, u * u * ay + 2 * u * t * my + t * t * by, between(ra, rb, t), c);
  }
}

void Px::sky(int y, int h, uint16_t top, uint16_t bottom) {
  static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  const int BANDS = 9;
  for (int j = 0; j < h; j++) {
    const int pos = j * BANDS * 16 / h, band = pos / 16, frac = pos % 16;
    const uint16_t lo = mix(top, bottom, band * 256 / BANDS), hi = mix(top, bottom, (band + 1) * 256 / BANDS);
    if (y + j < y0 || y + j >= y1) continue;
    uint16_t four[4];
    for (int i = 0; i < 4; i++) four[i] = swap16(BAYER[(y + j) & 3][i] < frac ? hi : lo);
    uint16_t *p = b + (y + j) * W;
    for (int x = x0; x < x1; x++) p[x] = four[x & 3];
  }
}

void Px::art(const char *const *rows, int n, int x, int y, const uint16_t *pal, bool mirror) {
  for (int j = 0; j < n; j++) {
    const char *r = rows[j];
    const int w = (int)strlen(r);
    for (int i = 0; i < w; i++) {
      const char k = r[mirror ? w - 1 - i : i];
      if (k != '.') dot(x + i, y + j, pal[k - 'a']);
    }
  }
}
