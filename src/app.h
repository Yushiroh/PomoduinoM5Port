// YushiPomo: what the app does (screens, keys, timing, alarm). Portable: no Arduino, no display library.
// The Cardputer (main.cpp), the browser preview (preview/) and the tests (test/) all run this same code.
#pragma once
#include <stdint.h>

#define APP_NAME "YushiPomo"
#define APP_VERSION "2.1"

// Keys arrive as characters; these three have no printable one.
enum : char { KEY_CH_DEL = 8, KEY_CH_ENTER = 13, KEY_CH_TURN = 14 /* the G0 button */ };

const int MAX_MINUTES = 99, MAX_ROUNDS = 9, MAX_VOLUME = 5;

struct Settings {
  int work = 25, brk = 5, longBrk = 15;   // minutes, 1-99
  int rounds = 4;                         // work rounds before the long break, 1-9
  int timer = 10;                         // Timer mode, minutes
  int volume = 3;                         // 0 = mute, 1-5
  int anim = 2;                           // animations: 0 off, 1 calm, 2 full
  bool flip = false;                      // screen upside down
  void clamp();
  bool operator==(const Settings &o) const {
    return work == o.work && brk == o.brk && longBrk == o.longBrk && rounds == o.rounds && timer == o.timer &&
           volume == o.volume && anim == o.anim && flip == o.flip;
  }
};

// The hardware, as thin as possible. Nothing here may wait.
struct Hal {
  virtual void tone(int hz, int ms) = 0;       // start a beep and return at once
  virtual void toneOff() = 0;
  virtual void volume(int v0to255) = 0;
  virtual void brightness(int v0to255) = 0;
  virtual void flip(bool upsideDown) = 0;
  virtual int battery() = 0;                   // 0-100, or below 0 = unknown
  virtual void save(const Settings &s) = 0;
};

enum class Screen : uint8_t { Splash, Menu, PomoSetup, TimerSetup, Run, Finished };
enum class Phase : uint8_t { Work, Break, LongBreak, Timer };
enum class Ask : uint8_t { None, Quit, Skip };

class App {
 public:
  void begin(Hal *hal, const Settings &saved, uint32_t now);
  void tick(uint32_t now);           // call often; now = millis(), may wrap around
  void key(char k, uint32_t now);    // one key press
  bool takeDirty() { bool d = dirty_; dirty_ = false; return d; }   // true = the picture changed

  void jump(Phase p, uint32_t leftMs, uint32_t now);   // the preview's scene buttons: any phase, any time left

  // what the screens show
  Settings cfg;
  Screen screen = Screen::Splash;
  Phase phase = Phase::Work;
  Ask ask = Ask::None;
  int step = 0;                      // setup page: 0 work, 1 break, 2 long break, 3 rounds
  int round = 1;                     // 1..cfg.rounds
  uint16_t doneMask = 0;             // bit r-1 = work round r was finished (not skipped)
  int pomodoros = 0;                 // finished since the app started (there is no clock battery, so no dates)
  bool paused = false;
  uint32_t keys = 0, starts = 0;     // key presses and phases started so far: the animations react to them
  char lastKey = 0;
  int battery = -1;                  // smoothed, below 0 = unknown

  uint32_t remainingMs() const { return elapsed_ < duration_ ? duration_ - elapsed_ : 0; }
  int remainingSec() const { return (int)((remainingMs() + 999) / 1000); }
  uint32_t elapsedMs() const { return elapsed_; }
  uint32_t durationMs() const { return duration_; }
  bool ringing() const { return ringing_; }
  bool flash() const { return ringing_ && (ringMs_ / 400) % 2 == 0; }
  bool dimmed() const { return dimmed_; }
  int doneInSet() const { int n = 0; for (uint16_t m = doneMask; m; m >>= 1) n += m & 1; return n; }

 private:
  Hal *hal_ = nullptr;
  Settings saved_;
  uint32_t last_ = 0, elapsed_ = 0, duration_ = 0, idle_ = 0, unsaved_ = 0, battMs_ = 0, ringMs_ = 0, ringLimit_ = 0;
  int ringBeeps_ = 2, lastBeep_ = -1, shownSec_ = -1;
  bool dirty_ = true, ringing_ = false, shownFlash_ = false, dimmed_ = false;

  void go(Screen s);
  void startPomodoro();
  void startTimer();
  void startPhase(Phase p, uint32_t carry);
  void nextPhase(bool completed, uint32_t carry);
  void ring(int beeps, uint32_t limit);
  void stopRing();
  void ringTick(uint32_t dt);
  void click();
  void setVolume(int v);
  void wake();
  void saveNow();
  void readBattery();
  void setupKey(char k, int &value, int max);
};
