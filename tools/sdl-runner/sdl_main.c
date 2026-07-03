/*
 * SDL2 host runner for esp32-box-apps game cores.
 *
 * Compiles the real portable core (game.c, built with -DGAME_HOST) and runs
 * it in a desktop window: mouse press/drag stands in for the GT911 touch
 * screen. This is the no-hardware harness that exercises the exact C code
 * that ships on the device — unlike the sim HTML ports, it cannot drift.
 *
 * Usage:
 *   <app>-sdl                    windowed, 2x scale, ~30 fps
 *   <app>-sdl --scale 3          windowed, 3x scale
 *   <app>-sdl --frames 90 --snapshot out.ppm
 *                                headless (dummy video driver): run N fixed
 *                                33ms steps, write final frame as PPM, exit.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>

#include "game.h"

#define FRAME_DT 0.033f

static uint16_t fb[GAME_W * GAME_H];

static int write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        return -1;
    }
    fprintf(f, "P6\n%d %d\n255\n", GAME_W, GAME_H);
    for (int i = 0; i < GAME_W * GAME_H; i++) {
        uint16_t p = fb[i]; /* natural RGB565 (GAME_HOST) */
        unsigned char rgb[3] = {
            (unsigned char)(((p >> 11) & 0x1F) << 3),
            (unsigned char)(((p >> 5) & 0x3F) << 2),
            (unsigned char)((p & 0x1F) << 3),
        };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    int scale = 2, frames = 0;
    const char *snapshot = NULL;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--scale") && i + 1 < argc) {
            scale = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--frames") && i + 1 < argc) {
            frames = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--snapshot") && i + 1 < argc) {
            snapshot = argv[++i];
        } else {
            fprintf(stderr, "unknown arg: %s\n", argv[i]);
            return 2;
        }
    }
    if (scale < 1 || scale > 8) scale = 2;

    if (snapshot) {
        /* Headless: no window needed, and no SDL either — just step the core. */
        game_init();
        if (frames <= 0) frames = 60;
        for (int i = 0; i < frames; i++) {
            game_update(FRAME_DT);
        }
        game_render(fb);
        if (write_ppm(snapshot) != 0) return 1;
        printf("wrote %s after %d frames\n", snapshot, frames);
        return 0;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow("esp32-box-apps — host runner",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       GAME_W * scale, GAME_H * scale, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, 0);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565,
                                         SDL_TEXTUREACCESS_STREAMING, GAME_W, GAME_H);
    if (!win || !ren || !tex) {
        fprintf(stderr, "SDL setup failed: %s\n", SDL_GetError());
        return 1;
    }

    game_init();

    bool pressed = false;
    int mx = 0, my = 0;
    uint32_t prev = SDL_GetTicks();
    bool quit = false;

    while (!quit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
                case SDL_QUIT:
                    quit = true;
                    break;
                case SDL_KEYDOWN:
                    if (ev.key.keysym.sym == SDLK_ESCAPE) quit = true;
                    break;
                case SDL_MOUSEBUTTONDOWN:
                    pressed = true;
                    mx = ev.button.x / scale;
                    my = ev.button.y / scale;
                    break;
                case SDL_MOUSEBUTTONUP:
                    pressed = false;
                    break;
                case SDL_MOUSEMOTION:
                    mx = ev.motion.x / scale;
                    my = ev.motion.y / scale;
                    break;
            }
        }

        uint32_t now = SDL_GetTicks();
        float dt = (float)(now - prev) / 1000.0f;
        prev = now;
        if (dt > 0.1f) dt = 0.1f;

        game_touch(pressed, mx, my);
        game_update(dt);
        game_render(fb);

        SDL_UpdateTexture(tex, NULL, fb, GAME_W * sizeof(uint16_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        SDL_Delay(1000 / 30);
    }

    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
