#ifndef _JD9165_LCD_H
#define _JD9165_LCD_H
#include <stdio.h>
#include "esp_lcd_panel_ops.h"

class jd9365_lcd
{
public:
    jd9365_lcd(int8_t lcd_rst);

    void begin();

    // Draw pixels into the hardware framebuffer (x_end/y_end are exclusive)
    void lcd_draw_bitmap(uint16_t x_start, uint16_t y_start,
                         uint16_t x_end,   uint16_t y_end,
                         uint8_t *color_data);

    void draw16bitbergbbitmap(uint16_t x, uint16_t y,
                              uint16_t w, uint16_t h,
                              uint16_t *color_data);
    void fillScreen(uint16_t color);

    // Returns the DPI panel's internal hardware framebuffer pointer.
    // Use with LV_DISPLAY_RENDER_MODE_DIRECT so LVGL renders straight
    // into the buffer the panel scans — no async DMA flush needed.
    void *get_frame_buffer(void);

    uint16_t width();
    uint16_t height();

private:
    int8_t _lcd_rst;
    void example_bsp_enable_dsi_phy_power();
    void example_bsp_init_lcd_backlight();
    void example_bsp_set_lcd_backlight(uint32_t level);
};
#endif
