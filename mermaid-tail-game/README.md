# Mermaid Tail Game 🧜‍♀️

A tiny touch-controlled mermaid animation for the **ESP32-S3-BOX-3**. Swipe on
the screen to make her tail wiggle: sideways swipes scoot her left/right (she
turns to face the way she's swimming), up/down swipes make her dive or rise.
Holding a finger down gently pulls her toward it. She bobs and idles when left
alone, with rising bubbles and swaying seaweed.

> This is a standalone ESP-IDF project — it does not depend on anything else in
> this repo. To migrate it elsewhere, move this whole directory.

## Device capabilities used

The ESP32-S3-BOX-3 has a 2.4" 320×240 LCD (ILI9341 over SPI) with a **GT911
capacitive touch screen** — that's the only input this game needs. (The board
also has two physical buttons, dual mics, a speaker, and an IMU, all unused
here.) Display and touch are brought up via Espressif's official
[`esp-box-3` BSP](https://components.espressif.com/components/espressif/esp-box-3_noglib)
(the `noglib` variant — no LVGL; we draw straight into an RGB565 framebuffer).

## Layout

| File | What it is |
|---|---|
| `main/game.c` / `game.h` | Portable game core: physics, controls, software renderer. No ESP-IDF dependencies — compiles on a host PC too. |
| `main/app_main.c` | ESP32 glue: BSP display + touch init, ~30 fps loop of poll-touch → update → render → blit. |
| `sim/mermaid_sim.html` | Browser simulator (same logic ported to JS). Open it in any browser and drag with the mouse / touch, or use arrow keys. |

## Build & flash

Requires [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/index.html) ≥ 5.1
(the BSP dependency is fetched automatically by the IDF component manager).

```sh
cd mermaid-tail-game
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor   # BOX-3 shows up as USB CDC (ttyACM*)
```

## Testing without hardware

Two options:

1. **Browser:** open `sim/mermaid_sim.html`.
2. **Host render of the real C code** (what runs on the device, minus the BSP
   glue): compile `main/game.c` with `-DGAME_HOST` plus a small `main()` that
   calls `game_init` / `game_touch` / `game_update` / `game_render` and dumps
   the RGB565 framebuffer. `GAME_HOST` disables the byte swap that the SPI
   panel needs, giving natural RGB565.

## Troubleshooting

- **Colors look wrong (red/blue swapped):** the `RGB()` macro in `game.c`
  pre-swaps bytes for the SPI panel; if your BSP/panel combo differs, build
  with the `GAME_HOST` byte order instead (see the `#ifdef` at the top).
- **Image mirrored:** `bsp_display_new()` applies the BOX-3's panel mirroring
  itself; if a BSP update changes that, adjust with
  `esp_lcd_panel_mirror(panel, …)` in `app_main.c`.
- **Touch feels inverted:** the GT911 on the BOX-3 needs no coordinate
  flipping (that matches the BSP's LVGL configuration); if yours differs, set
  the mirror flags via `esp_lcd_touch` config.
