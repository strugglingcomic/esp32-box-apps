# esp32-box-apps

Custom mini-apps, games, and animations for the **ESP32-S3-BOX-3** — home hobby
projects, mostly built for (and with) my daughter.

Each app lives in its own directory as a **self-contained ESP-IDF project** that
can be built and flashed standalone. The app *cores* are written as portable C
(no ESP-IDF dependencies) so the same logic can also be:

- run in a **browser simulator** for fast iteration without hardware,
- compiled on a **host PC** (`-DGAME_HOST`) for testing,
- embedded into the [Willow](https://github.com/strugglingcomic/willow) voice
  assistant firmware as launchable "easter egg" apps (Solitaire-with-Windows
  style) via the `willow_apps` component in that fork.

## Apps

| App | Description |
|---|---|
| [`mermaid-tail-game/`](mermaid-tail-game/) | Touch-controlled mermaid animation — swipe to swim, wiggle tail; bubbles and seaweed. |

## Hardware

[ESP32-S3-BOX-3](https://github.com/espressif/esp-box): 320×240 ILI9341 LCD
(SPI), GT911 capacitive touch, dual mics, speaker, IMU, two buttons.
Display/touch bring-up via the official
[`esp-box-3` BSP](https://components.espressif.com/components/espressif/esp-box-3_noglib)
(`noglib` variant — direct RGB565 framebuffer, no LVGL).

## Building (standalone)

Requires [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/index.html) ≥ 5.1:

```sh
cd <app-dir>
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor   # BOX-3 enumerates as USB CDC (ttyACM*)
```

## Developing without the device

1. **Browser sim** — each app ships a `sim/*.html` port of its core logic.
   Open in any browser; mouse-drag or touch stands in for the touchscreen.
2. **Host build of the real core** — compile the app's `game.c` with
   `-DGAME_HOST` and a small harness that dumps the RGB565 framebuffer.
3. **Emulator** — see each app's README; Wokwi / QEMU notes live alongside the
   app they apply to.

## App conventions

- `main/game.c` / `game.h` (or `app.c`/`app.h`): portable core — pure C,
  fixed 320×240 RGB565 framebuffer, entry points `*_init`, `*_touch`,
  `*_update`, `*_render`. No ESP-IDF includes.
- `main/app_main.c`: device glue only (BSP init, input poll, blit loop).
- `sim/`: browser port of the core for hardware-free iteration.

Keeping cores portable is what lets the Willow fork consume them unchanged.

## Provenance

`mermaid-tail-game` originally landed as
[willow-claude-dev#1](https://github.com/strugglingcomic/willow-claude-dev/pull/1)
before this repo existed as its proper home.
