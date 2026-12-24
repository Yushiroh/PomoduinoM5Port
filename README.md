# YushiPomo 2.1

A Pomodoro and countdown timer for the **M5Stack Cardputer ADV** (made to run on the original Cardputer too).
No Wi-Fi, no SD card needed.

## Pom and the scenes (2.1)

Pom, a pixel-art tomato drawn for this app, keeps you company. *Pomodoro* is Italian for tomato.

- **Work**: types, reads or thinks at a desk. Through the window the day goes from morning to night, and the plant grows
  from a sprout to a red tomato as the round goes on. In the last minute Pom gets excited.
- **Break**: a garden; Pom waves, drinks, stretches, looks around. The flowers open one after the other.
- **Long break**: asleep in a nightcap under the moon. **Timer**: a desert evening; the hourglass runs with your time.
- Paused, quitting, the alarm and the end of a session each have their own mood. Digits roll, screens wipe.
- **Animations: Full, Calm or Off** (key `3` in the menu, saved). Calm = only Pom and the slow scenery. Off = a still
  picture that changes with the time. When the screen dims, the animation slows down by itself.
- Nothing flashes hard, and painting runs in its own task: it never holds up a key, the alarm or the time.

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
| Menu | `1` Pomodoro, `2` Timer, `3` animations (Full, Calm, Off), `;` `.` volume (0 = Mute). `F` shows pictures per second |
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
EMSDK=~/emsdk test/screens.sh                       # picture tests: nothing left over, no flashing (after preview/build.sh)
python preview/check_preview.py preview/preview.html shots   # drives the preview (needs Playwright)
```

## How it is made

| File | What |
|---|---|
| `src/app.h`, `src/app.cpp` | the app: screens, keys, timing, alarm. No hardware, no display library |
| `src/screens.cpp` | puts every picture together: time, text, transitions, what Pom does. Letters come from M5GFX |
| `src/mascot.cpp` | draws Pom from a pose: squash, lean, hands, eyes, mouth |
| `src/scenes.cpp` | paints the scenes and the props |
| `src/px.h`, `src/px.cpp` | the pixel painter (discs, curves, dithered sky) |
| `src/main.cpp` | the Cardputer: keys, screen, speaker, battery, saved settings. Time and keys on one core, painting on the other |
| `preview/` | the browser: the same files except `main.cpp`, compiled to WebAssembly |

Time is the sum of `millis()` differences, so pauses and the 49-day `millis()` wrap don't disturb it, and the few
milliseconds a phase runs over go into the next one.

Uses [M5Cardputer](https://github.com/m5stack/M5Cardputer), M5Unified and
[M5GFX](https://github.com/m5stack/M5GFX) (based on LovyanGFX) by M5Stack and lovyan03.
