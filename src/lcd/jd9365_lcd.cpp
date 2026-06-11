#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_io.h"
#include "esp_ldo_regulator.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "Arduino.h"

#include "esp_lcd_jd9365.h"
#include "jd9365_lcd.h"

#define LCD_H_RES            800
#define LCD_V_RES            1280
#define MIPI_DPI_PX_FORMAT   (LCD_COLOR_PIXEL_FORMAT_RGB565)
#define LCD_BIT_PER_PIXEL    16

// MIPI DSI PHY power — VDD_MIPI_DPHY must be 2.5 V (LDO channel 3 on ESP32-P4)
#define MIPI_DSI_PHY_PWR_LDO_CHAN       3
#define MIPI_DSI_PHY_PWR_LDO_VOLTAGE_MV 2500

#define BK_LIGHT_ON_LEVEL  1
#define BK_LIGHT_OFF_LEVEL 0
#define PIN_NUM_BK_LIGHT   GPIO_NUM_23

static const char *TAG = "jd9365";

// Both handles are module-level so get_frame_buffer() can reach panel_handle
esp_lcd_panel_handle_t    panel_handle = NULL;
esp_lcd_panel_io_handle_t io_handle    = NULL;

// ─────────────────────────────────────────────────────────────────────────
jd9365_lcd::jd9365_lcd(int8_t lcd_rst) { _lcd_rst = lcd_rst; }

// ─────────────────────────────────────────────────────────────────────────
void jd9365_lcd::example_bsp_enable_dsi_phy_power()
{
    esp_ldo_channel_handle_t ldo_mipi_phy = NULL;
    esp_ldo_channel_config_t ldo_cfg = {
        .chan_id    = MIPI_DSI_PHY_PWR_LDO_CHAN,
        .voltage_mv = MIPI_DSI_PHY_PWR_LDO_VOLTAGE_MV,
    };
    ESP_ERROR_CHECK(esp_ldo_acquire_channel(&ldo_cfg, &ldo_mipi_phy));
    ESP_LOGI(TAG, "MIPI DSI PHY LDO on (2.5V)");
}

void jd9365_lcd::example_bsp_init_lcd_backlight()
{
    gpio_config_t bk_gpio_config = {
        .pin_bit_mask = 1ULL << PIN_NUM_BK_LIGHT,
        .mode         = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));
}

void jd9365_lcd::example_bsp_set_lcd_backlight(uint32_t level)
{
    gpio_set_level(PIN_NUM_BK_LIGHT, level);
}

// ─────────────────────────────────────────────────────────────────────────
void jd9365_lcd::begin()
{
    example_bsp_enable_dsi_phy_power();
    example_bsp_init_lcd_backlight();
    example_bsp_set_lcd_backlight(BK_LIGHT_OFF_LEVEL);

    // ── MIPI DSI bus ──────────────────────────────────────────────────────
    esp_lcd_dsi_bus_handle_t  mipi_dsi_bus;
    esp_lcd_dsi_bus_config_t  bus_config = JD9365_PANEL_BUS_DSI_2CH_CONFIG();
    ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&bus_config, &mipi_dsi_bus));
    ESP_LOGI(TAG, "MIPI DSI bus created");

    // ── DBI (command) channel ─────────────────────────────────────────────
    esp_lcd_dbi_io_config_t dbi_config = JD9365_PANEL_IO_DBI_CONFIG();
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_dbi(mipi_dsi_bus, &dbi_config, &io_handle));

    // ── DPI (pixel) channel ───────────────────────────────────────────────
    // num_fbs = 1 allocates ONE hardware framebuffer in PSRAM.
    // We retrieve its address with esp_lcd_dpi_panel_get_frame_buffer() and
    // give it directly to LVGL (RENDER_MODE_DIRECT) so LVGL renders straight
    // into the memory the panel scans — no async DMA flush race possible.
    esp_lcd_dpi_panel_config_t dpi_config =
        JD9365_800_1280_PANEL_60HZ_DPI_CONFIG(MIPI_DPI_PX_FORMAT);

    jd9365_vendor_config_t vendor_config = {
        .mipi_config = {
            .dsi_bus    = mipi_dsi_bus,
            .dpi_config = &dpi_config,
            .lane_num   = 2,
        },
    };

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num  = _lcd_rst,
        .rgb_ele_order   = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel  = LCD_BIT_PER_PIXEL,
        .vendor_config   = &vendor_config,
    };

    ESP_ERROR_CHECK(esp_lcd_new_panel_jd9365(io_handle, &panel_config, &panel_handle));
    ESP_LOGI(TAG, "JD9365 panel handle created");

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_LOGI(TAG, "Panel reset done");

    // panel_init() sends the full vendor init sequence which already ends with
    // SLPOUT (0x11, 120 ms delay) then DISPON (0x29).
    // Do NOT call esp_lcd_panel_disp_on_off() after this — it would send
    // a duplicate DISPON which confuses the JD9365 and causes a black screen.
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    ESP_LOGI(TAG, "Panel init done — display should be on");

    example_bsp_set_lcd_backlight(BK_LIGHT_ON_LEVEL);
    ESP_LOGI(TAG, "Backlight on");
}

// ─────────────────────────────────────────────────────────────────────────
// Returns the hardware framebuffer pointer for use with RENDER_MODE_DIRECT.
// Only valid after begin().
// ─────────────────────────────────────────────────────────────────────────
void *jd9365_lcd::get_frame_buffer(void)
{
    void *fb = NULL;
    // esp_lcd_dpi_panel_get_frame_buffer(panel, num_fbs_to_get, &fb0, &fb1, ...)
    esp_err_t err = esp_lcd_dpi_panel_get_frame_buffer(panel_handle, 1, &fb);
    if (err != ESP_OK || fb == NULL) {
        ESP_LOGE(TAG, "get_frame_buffer failed (0x%x) — falling back to NULL", err);
    } else {
        ESP_LOGI(TAG, "Hardware framebuffer @ %p", fb);
    }
    return fb;
}

// ─────────────────────────────────────────────────────────────────────────
void jd9365_lcd::lcd_draw_bitmap(uint16_t x_start, uint16_t y_start,
                                  uint16_t x_end,   uint16_t y_end,
                                  uint8_t *color_data)
{
    esp_lcd_panel_draw_bitmap(panel_handle, x_start, y_start, x_end, y_end, color_data);
}

void jd9365_lcd::draw16bitbergbbitmap(uint16_t x, uint16_t y,
                                       uint16_t w, uint16_t h,
                                       uint16_t *color_data)
{
    esp_lcd_panel_draw_bitmap(panel_handle, x, y, x + w, y + h, color_data);
}

void jd9365_lcd::fillScreen(uint16_t color)
{
    uint16_t *buf = (uint16_t *)heap_caps_malloc(
        LCD_H_RES * LCD_V_RES * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    if (!buf) { ESP_LOGE(TAG, "fillScreen alloc failed"); return; }
    for (int i = 0; i < LCD_H_RES * LCD_V_RES; i++) buf[i] = color;
    draw16bitbergbbitmap(0, 0, LCD_H_RES, LCD_V_RES, buf);
    free(buf);
}

uint16_t jd9365_lcd::width()  { return LCD_H_RES; }
uint16_t jd9365_lcd::height() { return LCD_V_RES; }
