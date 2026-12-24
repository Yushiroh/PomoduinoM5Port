# YushiPomo 2.0

A Pomodoro and countdown timer for the **M5Stack Cardputer ADV** (made to run on the original Cardputer too).
No Wi-Fi, no SD card needed.

## What it does

- **Pomodoro mode**: work and break follow each other by themselves; after the last round comes the long break, then
  "Session Finished!". Starts at 25 / 5 / 15 minutes and 4 rounds; everything can be changed (1-99 minutes, 1-9 rounds).
- **Timer mode**: one countdown, 1-99 minutes.
- Pause, skip, and quit (quitting, and skipping a work round, ask first; the time goes on while it asks).
- The alarm never blocks the keys. Any key stops it. By itself it stops after 10 seconds between phases and after
  a minute at the end. Muted, the title still flashes.
- Colours: yellow work, green break, blue long break, orange timer. The round dots: full = finished, ring = now.
- The screen dims after 30 seconds without a key; a key, or the next phase, wakes it.
- Times, rounds, volume and screen direction are saved. Finished Pomodoros are counted until you switch off (the
  Cardputer has no clock battery, so there are no dates). Skipped rounds don't count.

## Keys

| Where | Keys |
|---|---|
| Menu | `1` Pomodoro, `2` Timer, `;` `.` volume (0 = Mute) |
| Setting a time | `;` +1, `.` -1, `=` and `-` to the next 5, **Enter** next page, **Space** start now, **Del** back |
| Running | **Space** pause / resume, **S** skip, **Del** quit, `;` `.` volume |
| Alarm | any key stops it (and does nothing else) |
| Finished | **Space** again, **Del** menu |
| Anywhere | **G0** (the button) turns the screen upside down and back; `` ` `` works as Del |

## Install

See [HOW TO INSTALL.txt](HOW%20TO%20INSTALL.txt). Version 1 stays available as `yushiPomo_v1.bin`.

## Build

```bash
pio run                                             # .pio/build/cardputer/firmware.bin (app), firmware.factory.bin (all)
EMSDK=~/emsdk preview/build.sh                      # preview/preview.html: the app in a browser, one file
EMSDK=~/emsdk test/run.sh                           # logic tests (uses g++ or clang++ if there is one)
python preview/check_preview.py preview/preview.html shots   # drives the preview (needs Playwright)
```

## How it is made

| File | What |
|---|---|
| `src/app.h`, `src/app.cpp` | the app: screens, keys, timing, alarm. No hardware, no display library |
| `src/screens.cpp` | draws the screens on a 240x135 sprite with M5GFX |
| `src/main.cpp` | the Cardputer: keys, screen, speaker, battery, saved settings |
| `preview/` | the browser: the same `app.cpp` and `screens.cpp`, compiled to WebAssembly |

Time is the sum of `millis()` differences, so pauses and the 49-day `millis()` wrap don't disturb it, and the few
milliseconds a phase runs over go into the next one.

Uses [M5Cardputer](https://github.com/m5stack/M5Cardputer), M5Unified and
[M5GFX](https://github.com/m5stack/M5GFX) (based on LovyanGFX) by M5Stack and lovyan03.
