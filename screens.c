#include <string.h>

#include "screens.h"
#include "images.h"
#include "fonts.h"
#include "actions.h"
#include "vars.h"
#include "styles.h"


#include <string.h>

objects_t objects;

static const char *screen_names[] = { "Main" };
static const char *object_names[] = { "main", "obj0", "obj1" };

// ─────────────────────────────────────────────
//  COLOR PALETTE  (Home Assistant dark theme)
// ─────────────────────────────────────────────
#define HA_BG           0x111318
#define HA_CARD         0x1C1F26
#define HA_CARD_ON      0x1E3A5F
#define HA_HEADER       0x161920
#define HA_ACCENT       0x3B82F6
#define HA_ACCENT2      0xF59E0B
#define HA_GREEN        0x22C55E
#define HA_RED          0xEF4444
#define HA_TEXT         0xF1F5F9
#define HA_TEXT_DIM     0x94A3B8
#define HA_BORDER       0x2D3142
#define HA_DIVIDER      0x252836

// ─────────────────────────────────────────────
//  HELPER: rounded card container
// ─────────────────────────────────────────────
static lv_obj_t *create_card(lv_obj_t *parent, int x, int y, int w, int h, lv_color_t bg) {
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, w, h);
    lv_obj_set_style_bg_color(card, bg, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(card, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(card, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(card, lv_color_hex(HA_BORDER), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(card, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(card, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(card, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(card, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(card, 80, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

// ─────────────────────────────────────────────
//  HELPER: label
// ─────────────────────────────────────────────
static lv_obj_t *create_label(lv_obj_t *parent, int x, int y,
                               const char *text, const lv_font_t *font,
                               lv_color_t color) {
    lv_obj_t *lbl = lv_label_create(parent);
    lv_obj_set_pos(lbl, x, y);
    lv_obj_set_size(lbl, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_label_set_text_static(lbl, text);
    lv_obj_set_style_text_font(lbl, font, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(lbl, color, LV_PART_MAIN | LV_STATE_DEFAULT);
    return lbl;
}

// ─────────────────────────────────────────────
//  HELPER: status dot
// ─────────────────────────────────────────────
static void create_dot(lv_obj_t *parent, int x, int y, lv_color_t color) {
    lv_obj_t *dot = lv_obj_create(parent);
    lv_obj_set_pos(dot, x, y);
    lv_obj_set_size(dot, 14, 14);
    lv_obj_set_style_radius(dot, 7, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(dot, color, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(dot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(dot, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
}

// ─────────────────────────────────────────────
//  HELPER: toggle switch
// ─────────────────────────────────────────────
static lv_obj_t *create_toggle(lv_obj_t *parent, int x, int y, bool is_on) {
    lv_obj_t *sw = lv_switch_create(parent);
    lv_obj_set_pos(sw, x, y);
    lv_obj_set_size(sw, 90, 46);
    if (is_on) lv_obj_add_state(sw, LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(sw, lv_color_hex(HA_ACCENT), LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(sw, 255, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(sw, lv_color_hex(HA_BORDER), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(sw, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    return sw;
}

// ─────────────────────────────────────────────
//  HELPER: separator line
// ─────────────────────────────────────────────
static void create_separator(lv_obj_t *parent, int x, int y, int w) {
    lv_obj_t *line = lv_obj_create(parent);
    lv_obj_set_pos(line, x, y);
    lv_obj_set_size(line, w, 1);
    lv_obj_set_style_bg_color(line, lv_color_hex(HA_DIVIDER), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(line, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(line, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(line, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE);
}

lv_obj_t *tick_value_change_obj;

// ─────────────────────────────────────────────
//  MAIN SCREEN
// ─────────────────────────────────────────────
void create_screen_main() {
    
    

    // Root screen
    lv_obj_t *scr = lv_obj_create(0);
    objects.main = scr;
    lv_obj_set_pos(scr, 0, 0);
    lv_obj_set_size(scr, 800, 1280);
    lv_obj_set_style_bg_color(scr, lv_color_hex(HA_BG), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(scr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(scr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── HEADER ───────────────────────────────
    lv_obj_t *header = lv_obj_create(scr);
    objects.obj0 = header;
    lv_obj_set_pos(header, 0, 0);
    lv_obj_set_size(header, 800, 90);
    lv_obj_set_style_bg_color(header, lv_color_hex(HA_HEADER), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(header, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(header, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(header, lv_color_hex(HA_BORDER), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *home_icon = lv_image_create(header);
    lv_obj_set_pos(home_icon, 22, 10);
    lv_image_set_src(home_icon, &img_home);
    lv_image_set_scale(home_icon, 260);
    lv_obj_set_style_image_recolor(home_icon, lv_color_hex(HA_ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_image_recolor_opa(home_icon, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    create_label(header, 100, 18, "Smart Home", &lv_font_montserrat_40, lv_color_hex(HA_TEXT));
    create_label(header, 102, 62, "Good morning!", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));

    lv_obj_t *wifi_icon = lv_image_create(header);
    objects.obj1 = wifi_icon;
    lv_obj_set_pos(wifi_icon, 720, 20);
    lv_image_set_src(wifi_icon, &img_wifi);
    lv_image_set_scale(wifi_icon, 380);
    lv_obj_set_style_image_recolor(wifi_icon, lv_color_hex(HA_GREEN), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_image_recolor_opa(wifi_icon, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *ai_icon = lv_image_create(header);
    lv_obj_set_pos(ai_icon, 646, 20);
    lv_image_set_src(ai_icon, &img_ai);
    lv_image_set_scale(ai_icon, 380);
    lv_obj_set_style_image_recolor(ai_icon, lv_color_hex(HA_TEXT_DIM), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_image_recolor_opa(ai_icon, 200, LV_PART_MAIN | LV_STATE_DEFAULT);

    // ── SECTION: Overview ────────────────────
    create_label(scr, 30, 106, "Overview", &lv_font_montserrat_16, lv_color_hex(HA_TEXT_DIM));

    int card_w = 370, card_h = 160, cx1 = 30, cx2 = 400, row1 = 138, row2 = 318;

    // Card: Temperature
    lv_obj_t *c_temp = create_card(scr, cx1, row1, card_w, card_h, lv_color_hex(HA_CARD));
    create_dot(c_temp, 24, 24, lv_color_hex(HA_ACCENT));
    create_label(c_temp, 48, 18, "Living Room", &lv_font_montserrat_16, lv_color_hex(HA_TEXT));
    create_label(c_temp, 48, 46, "Temperature", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_label(c_temp, 24, 84, "24", &lv_font_montserrat_48, lv_color_hex(HA_TEXT));
    create_label(c_temp, 106, 90, "\xC2\xB0" "C", &lv_font_montserrat_24, lv_color_hex(HA_TEXT_DIM));
    create_label(c_temp, 200, 100, "Feels 23\xC2\xB0", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));

    // Card: Humidity
    lv_obj_t *c_hum = create_card(scr, cx2, row1, card_w, card_h, lv_color_hex(HA_CARD));
    create_dot(c_hum, 24, 24, lv_color_hex(0x38BDF8));
    create_label(c_hum, 48, 18, "Living Room", &lv_font_montserrat_16, lv_color_hex(HA_TEXT));
    create_label(c_hum, 48, 46, "Humidity", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_label(c_hum, 24, 84, "62", &lv_font_montserrat_48, lv_color_hex(HA_TEXT));
    create_label(c_hum, 100, 90, "%", &lv_font_montserrat_24, lv_color_hex(HA_TEXT_DIM));
    create_label(c_hum, 200, 100, "Normal", &lv_font_montserrat_14, lv_color_hex(HA_GREEN));

    // Card: Energy
    lv_obj_t *c_energy = create_card(scr, cx1, row2, card_w, card_h, lv_color_hex(HA_CARD));
    create_dot(c_energy, 24, 24, lv_color_hex(HA_ACCENT2));
    create_label(c_energy, 48, 18, "Energy", &lv_font_montserrat_16, lv_color_hex(HA_TEXT));
    create_label(c_energy, 48, 46, "Today's usage", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_label(c_energy, 24, 84, "3.2", &lv_font_montserrat_48, lv_color_hex(HA_TEXT));
    create_label(c_energy, 108, 90, "kWh", &lv_font_montserrat_24, lv_color_hex(HA_TEXT_DIM));
    create_label(c_energy, 200, 100, "\xe2\x86\x93 12% vs yesterday", &lv_font_montserrat_14, lv_color_hex(HA_GREEN));

    // Card: Security
    lv_obj_t *c_sec = create_card(scr, cx2, row2, card_w, card_h, lv_color_hex(HA_CARD));
    create_dot(c_sec, 24, 24, lv_color_hex(HA_GREEN));
    create_label(c_sec, 48, 18, "Security", &lv_font_montserrat_16, lv_color_hex(HA_TEXT));
    create_label(c_sec, 48, 46, "All doors & windows", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_separator(c_sec, 20, 78, 330);
    create_label(c_sec, 24, 88, "Front Door", &lv_font_montserrat_16, lv_color_hex(HA_TEXT));
    create_label(c_sec, 280, 88, "Locked", &lv_font_montserrat_16, lv_color_hex(HA_GREEN));
    create_label(c_sec, 24, 116, "Back Door", &lv_font_montserrat_16, lv_color_hex(HA_TEXT));
    create_label(c_sec, 280, 116, "Locked", &lv_font_montserrat_16, lv_color_hex(HA_GREEN));

    // ── SECTION: Lights ──────────────────────
    create_label(scr, 30, 498, "Lights", &lv_font_montserrat_16, lv_color_hex(HA_TEXT_DIM));

    lv_obj_t *c_lights = create_card(scr, 30, 528, 740, 320, lv_color_hex(HA_CARD));

    create_label(c_lights, 24, 24, "Living Room", &lv_font_montserrat_24, lv_color_hex(HA_TEXT));
    create_dot(c_lights, 26, 58, lv_color_hex(HA_ACCENT2));
    create_label(c_lights, 48, 52, "On  \xe2\x80\xa2  Warm White", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_toggle(c_lights, 626, 20, true);
    create_label(c_lights, 24, 82, "Brightness", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    lv_obj_t *slider1 = lv_slider_create(c_lights);
    lv_obj_set_pos(slider1, 24, 104);
    lv_obj_set_size(slider1, 600, 18);
    lv_slider_set_value(slider1, 75, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider1, lv_color_hex(HA_ACCENT), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(slider1, lv_color_hex(HA_BORDER), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(slider1, lv_color_hex(HA_TEXT), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(slider1, 9, LV_PART_MAIN | LV_STATE_DEFAULT);

    create_separator(c_lights, 20, 138, 700);
    create_label(c_lights, 24, 152, "Bedroom", &lv_font_montserrat_24, lv_color_hex(HA_TEXT));
    create_dot(c_lights, 26, 186, lv_color_hex(HA_TEXT_DIM));
    create_label(c_lights, 48, 180, "Off", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_toggle(c_lights, 626, 148, false);

    create_separator(c_lights, 20, 222, 700);
    create_label(c_lights, 24, 236, "Kitchen", &lv_font_montserrat_24, lv_color_hex(HA_TEXT));
    create_dot(c_lights, 26, 270, lv_color_hex(HA_ACCENT2));
    create_label(c_lights, 48, 264, "On  \xe2\x80\xa2  Cool White", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_toggle(c_lights, 626, 232, true);

    // ── SECTION: Climate ─────────────────────
    create_label(scr, 30, 870, "Climate", &lv_font_montserrat_16, lv_color_hex(HA_TEXT_DIM));

    lv_obj_t *c_climate = create_card(scr, 30, 900, 740, 200, lv_color_hex(HA_CARD_ON));
    create_label(c_climate, 24, 20, "Air Conditioner", &lv_font_montserrat_24, lv_color_hex(HA_TEXT));
    create_dot(c_climate, 26, 56, lv_color_hex(HA_ACCENT));
    create_label(c_climate, 48, 50, "On  \xe2\x80\xa2  Cooling  \xe2\x80\xa2  Auto Fan", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_toggle(c_climate, 626, 16, true);
    create_label(c_climate, 24, 90, "Target", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_label(c_climate, 24, 112, "22\xC2\xB0" "C", &lv_font_montserrat_40, lv_color_hex(HA_TEXT));
    lv_obj_t *slider2 = lv_slider_create(c_climate);
    lv_obj_set_pos(slider2, 200, 130);
    lv_obj_set_size(slider2, 440, 18);
    lv_slider_set_range(slider2, 16, 30);
    lv_slider_set_value(slider2, 22, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider2, lv_color_hex(HA_ACCENT), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(slider2, lv_color_hex(HA_BORDER), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(slider2, lv_color_hex(HA_TEXT), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(slider2, 9, LV_PART_MAIN | LV_STATE_DEFAULT);
    create_label(c_climate, 200, 108, "16\xC2\xB0", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_label(c_climate, 602, 108, "30\xC2\xB0", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));

    // ── SECTION: Devices ─────────────────────
    create_label(scr, 30, 1122, "Devices", &lv_font_montserrat_16, lv_color_hex(HA_TEXT_DIM));

    lv_obj_t *c_dev = create_card(scr, 30, 1152, 740, 100, lv_color_hex(HA_CARD));
    create_label(c_dev, 24, 16, "TV  \xe2\x80\xa2  Netflix", &lv_font_montserrat_24, lv_color_hex(HA_TEXT));
    create_dot(c_dev, 26, 56, lv_color_hex(HA_GREEN));
    create_label(c_dev, 48, 50, "On  \xe2\x80\xa2  Volume 32", &lv_font_montserrat_14, lv_color_hex(HA_TEXT_DIM));
    create_toggle(c_dev, 626, 28, true);

    tick_screen_main();
}

void tick_screen_main() {
    
    
}

typedef void (*tick_screen_func_t)();
tick_screen_func_t tick_screen_funcs[] = {
    tick_screen_main,
};
void tick_screen(int screen_index) {
    if (screen_index >= 0 && screen_index < 1) {
        tick_screen_funcs[screen_index]();
    }
}
void tick_screen_by_id(enum ScreensEnum screenId) {
    tick_screen(screenId - 1);
}

//
// Fonts
//
ext_font_desc_t fonts[] = {
#if LV_FONT_MONTSERRAT_8
    { "MONTSERRAT_8", &lv_font_montserrat_8 },
#endif
#if LV_FONT_MONTSERRAT_10
    { "MONTSERRAT_10", &lv_font_montserrat_10 },
#endif
#if LV_FONT_MONTSERRAT_12
    { "MONTSERRAT_12", &lv_font_montserrat_12 },
#endif
#if LV_FONT_MONTSERRAT_14
    { "MONTSERRAT_14", &lv_font_montserrat_14 },
#endif
#if LV_FONT_MONTSERRAT_16
    { "MONTSERRAT_16", &lv_font_montserrat_16 },
#endif
#if LV_FONT_MONTSERRAT_18
    { "MONTSERRAT_18", &lv_font_montserrat_16 },
#endif
#if LV_FONT_MONTSERRAT_20
    { "MONTSERRAT_20", &lv_font_montserrat_16 },
#endif
#if LV_FONT_MONTSERRAT_22
    { "MONTSERRAT_22", &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_24
    { "MONTSERRAT_24", &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_26
    { "MONTSERRAT_26", &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_28
    { "MONTSERRAT_28", &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_30
    { "MONTSERRAT_30", &lv_font_montserrat_32 },
#endif
#if LV_FONT_MONTSERRAT_32
    { "MONTSERRAT_32", &lv_font_montserrat_32 },
#endif
#if LV_FONT_MONTSERRAT_34
    { "MONTSERRAT_34", &lv_font_montserrat_32 },
#endif
#if LV_FONT_MONTSERRAT_36
    { "MONTSERRAT_36", &lv_font_montserrat_40 },
#endif
#if LV_FONT_MONTSERRAT_38
    { "MONTSERRAT_38", &lv_font_montserrat_40 },
#endif
#if LV_FONT_MONTSERRAT_40
    { "MONTSERRAT_40", &lv_font_montserrat_40 },
#endif
#if LV_FONT_MONTSERRAT_42
    { "MONTSERRAT_42", &lv_font_montserrat_40 },
#endif
#if LV_FONT_MONTSERRAT_44
    { "MONTSERRAT_44", &lv_font_montserrat_48 },
#endif
#if LV_FONT_MONTSERRAT_46
    { "MONTSERRAT_46", &lv_font_montserrat_48 },
#endif
#if LV_FONT_MONTSERRAT_48
    { "MONTSERRAT_48", &lv_font_montserrat_48 },
#endif
};

void create_screens() {
    

    lv_display_t *dispp = lv_display_get_default();
    lv_theme_t *theme = lv_theme_default_init(dispp,
        lv_palette_main(LV_PALETTE_BLUE),
        lv_palette_main(LV_PALETTE_ORANGE),
        true,
        LV_FONT_DEFAULT);
    lv_display_set_theme(dispp, theme);

    
    

    create_screen_main();
}
