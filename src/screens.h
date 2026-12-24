// Paints the app on a 240x135, 16-bit sprite: scene, mascot, time, transitions. Same code and fonts on the Cardputer
// and in the preview. It only looks at the app: nothing here can hold up a key, the alarm or the countdown.
#pragma once
#ifdef ARDUINO
#include <M5GFX.h>
#else
#include <lgfx/v1/LGFX_Sprite.hpp>
#endif
#include <stdlib.h>
#include "app.h"
#include "scenes.h"

struct Band { int16_t x, y, w, h; };

class Stage {
 public:
  Stage() {}
  ~Stage() { for (Word &w : words_) free(w.mask); }
  Stage(const Stage &) = delete;
  void begin(lgfx::LGFX_Sprite *canvas, uint16_t *backdrop = nullptr);   // backdrop: BACKDROP pixels to keep the slow scenery in (optional, faster)
  static const int BACKDROP = W * (GROUND - 16);
  bool frame(const App &app, uint32_t now, bool changed);   // true = a new picture was painted (now: the animation clock)
  int changes(uint16_t *shown, Band *out);            // what differs from the picture on the screen (up to 27 bands); updates it
  int fps = 0;                                        // shown in the top bar when above 0 (key F in the menu)

 private:
  lgfx::LGFX_Sprite *cv = nullptr;
  Px px{nullptr};
  uint32_t now_ = 0, last_ = 0, drawn_ = 0, scene_ = 0;
  bool first_ = true, full_ = true, still_ = false;

  // what was on screen before, to notice what changed, and when it did
  Screen screen_ = Screen::Splash;
  uint32_t starts_ = 0, keys_ = 0, enterAt_ = 0, keyAt_ = 0, valueAt_ = 0, dotAt_ = 0, askAt_ = 0, curtainAt_ = 0, pressAt_ = 0;
  int step_ = 0, value_ = 0, valueDir_ = 1, pomodoros_ = 0, press_ = 0;
  Ask ask_ = Ask::None;
  uint16_t curtainColor_ = 0;
  char time_[6] = "", before_[6] = "";
  uint32_t rollAt_[5] = {0, 0, 0, 0, 0};

  // mascot
  Pose pose_;
  bool poseNew_ = true;
  int act_ = 0;
  uint32_t actAt_ = 0, actEnd_ = 0, blinkAt_ = 0, seed_ = 1;
  float prop_ = 0;                                    // 0..1: how far the act's prop has come up

  uint8_t digits_[11][48][10];                        // 0-9 and ":", 40x48, two bits a pixel: ink outline and fill

  lgfx::LGFX_Sprite scratch_;

  uint32_t since(uint32_t t) const { return now_ - t; }
  float after(uint32_t t, float ms) const { return full_ ? clamp01(since(t) / ms) : 1; }   // 0..1; at once unless full
  void notice(const App &app);
  void paint(const App &app);
  // Letters are drawn by M5GFX once and kept as a mask; after that they are only copied.
  struct Word { char s[28]; const lgfx::IFont *font; bool outline; int16_t w, h, cols, rows; uint8_t *mask; uint32_t used; };
  Word words_[30] = {};
  uint32_t tick_ = 0;
  const Word &word(const char *s, const lgfx::IFont *f, bool outline);
  void put(const char *s, int x, int y, uint16_t c, const lgfx::IFont *f, lgfx::textdatum_t d, bool outline, uint16_t ink);
  uint16_t *backdrop_ = nullptr;
  uint32_t backdropAt_ = 0;
  void text(const char *s, int x, int y, uint16_t c, const lgfx::IFont *f, lgfx::textdatum_t d = lgfx::textdatum_t::middle_center);
  void label(const char *s, int x, int y, uint16_t c, const lgfx::IFont *f, uint16_t ink, lgfx::textdatum_t d = lgfx::textdatum_t::middle_center);
  void topBar(const App &app, const char *left);
  struct Hint { const char *key, *what; };
  void hints(const Hint *h, int n);
  template <int N> void hints(const Hint (&h)[N]) { hints(h, N); }
  void digit(int d, int x, int y, uint16_t top, uint16_t bottom);
  void bigTime(const App &app, int cx, int cy, uint16_t top, uint16_t bottom);
  void progressBar(const App &app, uint16_t c);

  int pickAct(int n, uint32_t shortest, uint32_t longest);
  void show(const Pose &target, float speed = 90);    // glide there; draws nothing
  void idleMoves(Pose &t, float strength = 1);        // breathing, blinking, a tiny jump after a key
  void splash(const App &app);
  void menu(const App &app);
  void setup(const App &app);
  void run(const App &app);
  void finished(const App &app);
  void runMascot(const App &app, const Light &l);
};
