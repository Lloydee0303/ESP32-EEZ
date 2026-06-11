#pragma once

// ── Display resolution (native portrait) ──────────────────────────────────
#define LCD_H_RES 800
#define LCD_V_RES 1280

// ── LCD pins ───────────────────────────────────────────────────────────────
#define LCD_RST   27   // MIPI DSI panel reset
#define LCD_LED   23   // Backlight GPIO (also controlled via I2C 0x45/0x86)

// ── Goodix touch (10.1-DSI-TOUCH-A uses Goodix GT911 / GT1151) ────────────
#define TP_I2C_SDA  7
#define TP_I2C_SCL  8
#define TP_RST      22
#define TP_INT      21

// ── Backlight I2C control (per Waveshare 10.1-DSI-TOUCH-A spec) ───────────
//  Device address : 0x45
//  Register       : 0x86
//  Value range    : 0x00 (off) … 0xFF (full brightness)
#define BL_I2C_ADDR 0x45
#define BL_I2C_REG  0x86
