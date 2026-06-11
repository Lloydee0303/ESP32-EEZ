/**
 * ESP32-P4 + Waveshare 10.1-DSI-TOUCH-A
 * LCD  : JD9365  800×1280  MIPI-DSI 2-lane  60 Hz  RGB565
 * Touch: GSL3680 capacitive (I²C)
 * BL   : GPIO 23 (hardware) + I²C device 0x45 reg 0x86 (software brightness)
 *
 * LVGL 9.x | native portrait 800×1280 | RGB565 | RENDER_MODE_DIRECT
 *
 * ROOT CAUSE OF BLACK SCREEN (fixed here):
 *   esp_lcd_panel_draw_bitmap() for MIPI DPI panels on ESP32-P4 is ASYNC
 *   (uses DMA2D). The previous code called lv_display_flush_ready() immediately
 *   after draw_bitmap — LVGL then overwrote the buffer before DMA finished
 *   reading it, producing a black or corrupted screen.
 *
 *   FIX: Use LV_DISPLAY_RENDER_MODE_DIRECT with the panel's own hardware
 *   framebuffer (from esp_lcd_dpi_panel_get_frame_buffer). LVGL renders
 *   directly into the memory the MIPI DPI controller scans out continuously.
 *   No DMA transfer is needed in the flush callback at all — flush_ready()
 *   is called immediately because the screen already shows whatever is in
 *   the framebuffer.
 */

#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>
#include "pins_config.h"

#include "src/lcd/jd9365_lcd.h"
#include "src/touch/gsl3680_touch.h"

// ── Forward declarations from EEZ-generated screens.c ─────────────────────
extern "C" {
  typedef struct { void *main; void *obj0; void *obj1; } objects_t;
  extern objects_t objects;
  void create_screen_main();
}

// ── Driver instances ───────────────────────────────────────────────────────
jd9365_lcd    lcd   = jd9365_lcd(LCD_RST);
gsl3680_touch touch = gsl3680_touch(TP_I2C_SDA, TP_I2C_SCL, TP_RST, TP_INT);

// ── RFID ──────────────────────────────────────────────────────────────────
#define RFID_RX_PIN 33
#define RFID_TX_PIN 32
HardwareSerial   rfidSerial(1);
static uint8_t   rfid_buf[32];
static int       rfid_idx       = 0;
static uint32_t  rfid_last_byte = 0;
String nfcMatchedString = "";

// ── LVGL ──────────────────────────────────────────────────────────────────
static lv_display_t *disp;

// ─────────────────────────────────────────────────────────────────────────
// Backlight brightness via I²C (0x00 off … 0xFF full)
// Device 0x45, register 0x86 — per Waveshare 10.1-DSI-TOUCH-A spec
// ─────────────────────────────────────────────────────────────────────────
static void backlight_set(uint8_t brightness)
{
    Wire.beginTransmission(BL_I2C_ADDR);
    Wire.write(BL_I2C_REG);
    Wire.write(brightness);
    uint8_t err = Wire.endTransmission();
    if (err) Serial.printf("[BL] I2C err=%d (GPIO backlight still on)\n", err);
}

// ─────────────────────────────────────────────────────────────────────────
// LVGL flush — RENDER_MODE_DIRECT: LVGL already wrote into the hardware
// framebuffer; the panel is scanning it out continuously.
// Just acknowledge immediately — no DMA, no wait.
// ─────────────────────────────────────────────────────────────────────────
static void my_disp_flush(lv_display_t *d, const lv_area_t *area, uint8_t *color_map)
{
    (void)area; (void)color_map;   // not used in DIRECT mode
    lv_display_flush_ready(d);
}

// ─────────────────────────────────────────────────────────────────────────
// LVGL touch read
// ─────────────────────────────────────────────────────────────────────────
static void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    uint16_t tx, ty;
    if (touch.getTouch(&tx, &ty)) {
        data->state   = LV_INDEV_STATE_PR;
        data->point.x = (lv_coord_t)tx;
        data->point.y = (lv_coord_t)ty;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

// ─────────────────────────────────────────────────────────────────────────
// RFID
// ─────────────────────────────────────────────────────────────────────────
static void rfid_update(void)
{
    while (rfidSerial.available()) {
        uint8_t b = rfidSerial.read();
        if (rfid_idx == 0) rfid_last_byte = millis();
        if (rfid_idx < (int)sizeof(rfid_buf)) rfid_buf[rfid_idx++] = b;
        rfid_last_byte = millis();
    }
    if (rfid_idx > 0 && (millis() - rfid_last_byte > 20)) {
        Serial.print("NFC raw: ");
        for (int i = 0; i < rfid_idx; i++) {
            if (rfid_buf[i] < 16) Serial.print("0");
            Serial.print(rfid_buf[i], HEX); Serial.print(" ");
        }
        Serial.println();
        if (rfid_idx >= 8) {
            nfcMatchedString = "";
            for (int i = 6; i >= 3; i--) {
                if (rfid_buf[i] < 16) nfcMatchedString += "0";
                nfcMatchedString += String(rfid_buf[i], HEX);
            }
            nfcMatchedString.toUpperCase();
            Serial.println("NFC ID: " + nfcMatchedString);
        }
        rfid_idx = 0;
    }
}

// ─────────────────────────────────────────────────────────────────────────
// Quick color-band test — draws 8 solid bands directly into the HW framebuffer
// to confirm the LCD pipeline is working before LVGL starts.
// ─────────────────────────────────────────────────────────────────────────
static void lcd_color_test(void *fb)
{
    if (!fb) return;
    const uint16_t colors[] = {
        0xF800, 0x07E0, 0x001F, 0xFFE0,
        0xF81F, 0x07FF, 0xFFFF, 0x0000
    };
    uint16_t *p = (uint16_t *)fb;
    const int band_h = LCD_V_RES / 8;   // 160 lines each
    for (int b = 0; b < 8; b++)
        for (int i = 0; i < LCD_H_RES * band_h; i++)
            p[b * LCD_H_RES * band_h + i] = colors[b];
    Serial.println("[TEST] 8 color bands written to framebuffer");
}

// ─────────────────────────────────────────────────────────────────────────
void setup()
{
    Serial.begin(115200);
    delay(2000);
    Serial.println("\n=== 10.1-DSI-TOUCH-A boot ===");

    rfidSerial.begin(9600, SERIAL_8N1, RFID_RX_PIN, RFID_TX_PIN);

    // ── GPIO backlight on immediately as hard fallback ────────────────────
    pinMode(LCD_LED, OUTPUT);
    digitalWrite(LCD_LED, HIGH);

    // ── LCD init (MIPI-DSI + JD9365 vendor sequence) ─────────────────────
    Serial.println("[LCD] init...");
    lcd.begin();
    Serial.println("[LCD] init done");

    // ── Get hardware framebuffer ──────────────────────────────────────────
    void *fb = lcd.get_frame_buffer();
    if (!fb) {
        Serial.println("FATAL: could not get hardware framebuffer!");
        while (1) delay(1000);
    }
    Serial.printf("[LCD] HW framebuffer @ %p\n", fb);

    // ── Draw color bands into the framebuffer to verify LCD is working ────
    lcd_color_test(fb);
    delay(2000);   // leave test pattern visible for 2 s

    // ── I2C — ONE Wire.begin() covers both touch and backlight ────────────
    Wire.begin(TP_I2C_SDA, TP_I2C_SCL);
    Wire.setClock(400000);
    backlight_set(0xFF);
    Serial.println("[BL] I2C brightness set to max");

    // ── Touch ─────────────────────────────────────────────────────────────
    touch.begin();
    Serial.println("[Touch] init done");

    // ── LVGL init ─────────────────────────────────────────────────────────
    lv_init();

    // Create display using the HARDWARE FRAMEBUFFER directly.
    // RENDER_MODE_DIRECT: LVGL renders into `fb`; the panel scans it out.
    // No DMA flush race is possible because the panel reads `fb` continuously.
    const size_t fb_size = LCD_H_RES * LCD_V_RES * sizeof(uint16_t);  // 2 048 000 bytes

    disp = lv_display_create(LCD_H_RES, LCD_V_RES);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(disp, my_disp_flush);
    lv_display_set_buffers(disp, fb, NULL, fb_size, LV_DISPLAY_RENDER_MODE_DIRECT);

    Serial.println("[LVGL] display configured (DIRECT mode, HW framebuffer)");

    // ── Touch input device ────────────────────────────────────────────────
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    // ── Build and load UI ─────────────────────────────────────────────────
    create_screen_main();
    lv_scr_load((lv_obj_t *)objects.main);
    Serial.println("[UI] screen loaded");

    Serial.println("=== Boot complete ===");
}

// ─────────────────────────────────────────────────────────────────────────
void loop()
{
    rfid_update();
    lv_tick_inc(5);
    lv_timer_handler();
    delay(5);
}
