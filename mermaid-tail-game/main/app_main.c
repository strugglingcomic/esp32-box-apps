/*
 * Mermaid Tail Game — ESP32-S3-BOX-3 entry point.
 *
 * Thin glue around the portable game core in game.c: brings up the LCD and
 * GT911 touch via the esp-box-3 BSP, then runs a ~30 fps loop of
 * poll touch -> update -> render -> blit.
 */
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "bsp/touch.h"

#include "game.h"

static const char *TAG = "mermaid";

static SemaphoreHandle_t s_flush_done;

static bool on_color_trans_done(esp_lcd_panel_io_handle_t io,
                                esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    (void)io;
    (void)edata;
    (void)user_ctx;
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_flush_done, &woken);
    return woken == pdTRUE;
}

void app_main(void)
{
    /* --- display --- */
    esp_lcd_panel_handle_t panel = NULL;
    esp_lcd_panel_io_handle_t io = NULL;
    const bsp_display_config_t disp_cfg = {
        .max_transfer_sz = GAME_W * GAME_H * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(bsp_display_new(&disp_cfg, &panel, &io));

    s_flush_done = xSemaphoreCreateBinary();
    const esp_lcd_panel_io_callbacks_t cbs = {
        .on_color_trans_done = on_color_trans_done,
    };
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io, &cbs, NULL));

    /* --- touch --- */
    ESP_ERROR_CHECK(bsp_i2c_init());
    esp_lcd_touch_handle_t touch = NULL;
    const bsp_touch_config_t touch_cfg = { 0 };
    ESP_ERROR_CHECK(bsp_touch_new(&touch_cfg, &touch));

    /* --- framebuffer --- */
    uint16_t *fb = heap_caps_malloc(GAME_W * GAME_H * sizeof(uint16_t),
                                    MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (fb == NULL) {
        ESP_LOGW(TAG, "no internal DMA memory for framebuffer, using PSRAM");
        fb = heap_caps_malloc(GAME_W * GAME_H * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    }
    assert(fb != NULL);

    /* --- first frame, then light up the panel --- */
    game_init();
    game_render(fb);
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, 0, GAME_W, GAME_H, fb));
    xSemaphoreTake(s_flush_done, pdMS_TO_TICKS(100));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
    ESP_ERROR_CHECK(bsp_display_backlight_on());
    bsp_display_brightness_set(90);
    ESP_LOGI(TAG, "mermaid ready — wiggle away!");

    int64_t prev_us = esp_timer_get_time();
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        esp_lcd_touch_read_data(touch);
        uint16_t tx[1] = { 0 }, ty[1] = { 0 };
        uint8_t cnt = 0;
        bool pressed = esp_lcd_touch_get_coordinates(touch, tx, ty, NULL, &cnt, 1);
        game_touch(pressed && cnt > 0, tx[0], ty[0]);

        int64_t now_us = esp_timer_get_time();
        float dt = (float)(now_us - prev_us) / 1e6f;
        prev_us = now_us;
        if (dt > 0.1f) dt = 0.1f;
        game_update(dt);

        game_render(fb);
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, 0, GAME_W, GAME_H, fb));
        xSemaphoreTake(s_flush_done, pdMS_TO_TICKS(100));

        vTaskDelayUntil(&wake, pdMS_TO_TICKS(33)); /* ~30 fps */
    }
}
