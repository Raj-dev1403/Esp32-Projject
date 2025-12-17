/**
 * @file a320_autopilot.cpp
 * @brief A320 FCU Autopilot Panel - Pixel Perfect Implementation
 * @version 4.0
 * @date 2024
 * 
 * Exact replica matching the web UI and reference implementation
 */

#include "a320/a320_autopilot.h"
#include "ui_components.h"
#include <Arduino.h>

// ==================== EXACT COLORS FROM REFERENCE ====================
#define COL_PANEL_BG    0x5a6c7d  // Slate Blue/Grey panel
#define COL_LCD_BG      0x000000  // Pure black LCD background
#define COL_LCD_TEXT    0xff9500  // Amber display text
#define COL_LCD_DIM     0x553300  // Dim amber
#define COL_LABEL       0xd1d5db  // Light grey labels
#define COL_BTN_BG      0x0f0f10  // Dark button background
#define COL_BTN_BORDER  0x000000  // Black button border
#define COL_KNOB_RING   0x2d3748  // Dark grey ring
#define COL_KNOB_FACE   0xcbd5e1  // Light grey knob face
#define COL_LED_GREEN   0x00ff00  // Green LED indicator

// ==================== FCU STATE ====================
static struct {
    int16_t spd;
    int16_t hdg;
    int32_t alt;
    int16_t vs;
    bool spd_managed;
    bool hdg_managed;
    bool ap1_active;
    bool ap2_active;
    bool athr_active;
    bool loc_active;
    bool appr_active;
    bool exped_active;
} fcu_state = {
    .spd = 250,
    .hdg = 360,
    .alt = 30500,
    .vs = 0,
    .spd_managed = true,
    .hdg_managed = true,
    .ap1_active = true,
    .ap2_active = true,
    .athr_active = true,
    .loc_active = true,
    .appr_active = true,
    .exped_active = true
};

// Widget references
static fcu_knob_t* knob_spd = nullptr;
static fcu_knob_t* knob_hdg = nullptr;
static fcu_knob_t* knob_alt = nullptr;
static fcu_knob_t* knob_vs = nullptr;

// Display labels
static lv_obj_t* lbl_spd_value = nullptr;
static lv_obj_t* lbl_hdg_value = nullptr;
static lv_obj_t* lbl_alt_value = nullptr;
static lv_obj_t* lbl_vs_value = nullptr;
static lv_obj_t* dot_spd = nullptr;
static lv_obj_t* dot_hdg = nullptr;
static lv_obj_t* dot_alt = nullptr;

// Button references with LED bars
static lv_obj_t* btn_ap1 = nullptr;
static lv_obj_t* btn_ap2 = nullptr;
static lv_obj_t* btn_athr = nullptr;
static lv_obj_t* btn_loc = nullptr;
static lv_obj_t* btn_appr = nullptr;
static lv_obj_t* btn_exped = nullptr;

static lv_obj_t* led_ap1 = nullptr;
static lv_obj_t* led_ap2 = nullptr;
static lv_obj_t* led_athr = nullptr;
static lv_obj_t* led_loc = nullptr;
static lv_obj_t* led_appr = nullptr;
static lv_obj_t* led_exped = nullptr;

// ==================== HELPER FUNCTIONS ====================

/**
 * @brief Create Korry-style button with LED bar indicator
 */
lv_obj_t* create_korry_button(lv_obj_t* parent, const char* text, bool active, lv_obj_t** led_ref) {
    // Button container
    lv_obj_t* btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 70, 50);
    lv_obj_set_style_bg_color(btn, lv_color_hex(COL_BTN_BG), 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(COL_BTN_BORDER), 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_radius(btn, 4, 0);
    lv_obj_set_style_shadow_width(btn, 5, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_50, 0);
    
    // LED bar at top
    lv_obj_t* led = lv_obj_create(btn);
    lv_obj_set_size(led, 50, 4);
    lv_obj_align(led, LV_ALIGN_TOP_MID, 0, 6);
    lv_obj_set_style_bg_color(led, active ? lv_color_hex(COL_LED_GREEN) : lv_color_hex(0x222222), 0);
    lv_obj_set_style_border_width(led, 0, 0);
    lv_obj_set_style_radius(led, 2, 0);
    
    if (active) {
        lv_obj_set_style_shadow_width(led, 8, 0);
        lv_obj_set_style_shadow_color(led, lv_color_hex(COL_LED_GREEN), 0);
        lv_obj_set_style_shadow_opa(led, LV_OPA_80, 0);
    }
    
    if (led_ref) *led_ref = led;
    
    // Button label
    lv_obj_t* label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 5);
    
    return btn;
}

/**
 * @brief Update LED bar state
 */
void update_led_state(lv_obj_t* led, bool active) {
    if (!led) return;
    
    lv_obj_set_style_bg_color(led, active ? lv_color_hex(COL_LED_GREEN) : lv_color_hex(0x222222), 0);
    lv_obj_set_style_shadow_width(led, active ? 8 : 0, 0);
    
    if (active) {
        lv_obj_set_style_shadow_color(led, lv_color_hex(COL_LED_GREEN), 0);
        lv_obj_set_style_shadow_opa(led, LV_OPA_80, 0);
    }
}

/**
 * @brief Create LCD display with managed dot
 */
lv_obj_t* create_lcd_display(lv_obj_t* parent, const char* label_left, const char* label_right, 
                              const char* value, int width, lv_obj_t** dot_ref) {
    // Container
    lv_obj_t* cont = lv_obj_create(parent);
    lv_obj_set_size(cont, width, 110);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_style_pad_all(cont, 8, 0);
    
    // Top label row
    if (label_left || label_right) {
        lv_obj_t* label_row = lv_obj_create(cont);
        lv_obj_set_size(label_row, LV_PCT(100), 18);
        lv_obj_align(label_row, LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_set_style_bg_opa(label_row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(label_row, 0, 0);
        lv_obj_set_style_pad_all(label_row, 0, 0);
        lv_obj_set_flex_flow(label_row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(label_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        
        if (label_left) {
            lv_obj_t* lbl = lv_label_create(label_row);
            lv_label_set_text(lbl, label_left);
            lv_obj_set_style_text_color(lbl, lv_color_hex(COL_LCD_TEXT), 0);
            lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, 0);
            lv_obj_set_style_text_opa(lbl, LV_OPA_70, 0);
        }
        
        if (label_right) {
            lv_obj_t* lbl = lv_label_create(label_row);
            lv_label_set_text(lbl, label_right);
            lv_obj_set_style_text_color(lbl, lv_color_hex(COL_LCD_TEXT), 0);
            lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, 0);
            lv_obj_set_style_text_opa(lbl, LV_OPA_70, 0);
        }
    }
    
    // Value label
    lv_obj_t* val_lbl = lv_label_create(cont);
    lv_label_set_text(val_lbl, value);
    lv_obj_set_style_text_color(val_lbl, lv_color_hex(COL_LCD_TEXT), 0);
    lv_obj_set_style_text_font(val_lbl, &lv_font_montserrat_48, 0);
    lv_obj_align(val_lbl, LV_ALIGN_BOTTOM_RIGHT, -8, -5);
    
    // Managed mode dot
    if (dot_ref) {
        lv_obj_t* dot = lv_obj_create(cont);
        lv_obj_set_size(dot, 10, 10);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dot, lv_color_hex(COL_LCD_TEXT), 0);
        lv_obj_set_style_border_width(dot, 0, 0);
        lv_obj_align(dot, LV_ALIGN_BOTTOM_RIGHT, -2, -18);
        lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN); // Hidden by default
        *dot_ref = dot;
    }
    
    return val_lbl;
}

/**
 * @brief Create vertical divider line
 */
void create_divider(lv_obj_t* parent, int x) {
    lv_obj_t* line = lv_obj_create(parent);
    lv_obj_set_size(line, 1, 310);
    lv_obj_set_pos(line, x, 110);
    lv_obj_set_style_bg_color(line, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_20, 0);
    lv_obj_set_style_border_width(line, 0, 0);
}

// ==================== CALLBACKS ====================

void on_spd_change(int32_t value) {
    fcu_state.spd = value;
    if (lbl_spd_value) lv_label_set_text_fmt(lbl_spd_value, "%d", (int)value);
    Serial.printf("[FCU] SPD: %d\n", (int)value);
}

void on_hdg_change(int32_t value) {
    fcu_state.hdg = value;
    if (lbl_hdg_value) lv_label_set_text_fmt(lbl_hdg_value, "%03d", (int)value);
    Serial.printf("[FCU] HDG: %d\n", (int)value);
}

void on_alt_change(int32_t value) {
    fcu_state.alt = value;
    if (lbl_alt_value) lv_label_set_text_fmt(lbl_alt_value, "%d", (int)value);
    Serial.printf("[FCU] ALT: %d\n", (int)value);
}

void on_vs_change(int32_t value) {
    fcu_state.vs = value;
    if (lbl_vs_value) {
        if (value == 0) lv_label_set_text(lbl_vs_value, "0");
        else lv_label_set_text_fmt(lbl_vs_value, "%+d", (int)value);
    }
    Serial.printf("[FCU] V/S: %+d\n", (int)value);
}

void on_spd_push() {
    fcu_state.spd_managed = true;
    if (dot_spd) lv_obj_clear_flag(dot_spd, LV_OBJ_FLAG_HIDDEN);
    Serial.println("[FCU] SPD -> MANAGED");
}

void on_spd_pull() {
    fcu_state.spd_managed = false;
    if (dot_spd) lv_obj_add_flag(dot_spd, LV_OBJ_FLAG_HIDDEN);
    Serial.println("[FCU] SPD -> SELECTED");
}

void on_hdg_push() {
    fcu_state.hdg_managed = true;
    if (dot_hdg) lv_obj_clear_flag(dot_hdg, LV_OBJ_FLAG_HIDDEN);
    Serial.println("[FCU] HDG -> MANAGED");
}

void on_hdg_pull() {
    fcu_state.hdg_managed = false;
    if (dot_hdg) lv_obj_add_flag(dot_hdg, LV_OBJ_FLAG_HIDDEN);
    Serial.println("[FCU] HDG -> SELECTED");
}

void on_ap1_click(lv_event_t* e) {
    fcu_state.ap1_active = !fcu_state.ap1_active;
    update_led_state(led_ap1, fcu_state.ap1_active);
    Serial.printf("[FCU] AP1: %s\n", fcu_state.ap1_active ? "ON" : "OFF");
}

void on_ap2_click(lv_event_t* e) {
    fcu_state.ap2_active = !fcu_state.ap2_active;
    update_led_state(led_ap2, fcu_state.ap2_active);
    Serial.printf("[FCU] AP2: %s\n", fcu_state.ap2_active ? "ON" : "OFF");
}

void on_athr_click(lv_event_t* e) {
    fcu_state.athr_active = !fcu_state.athr_active;
    update_led_state(led_athr, fcu_state.athr_active);
    Serial.printf("[FCU] A/THR: %s\n", fcu_state.athr_active ? "ON" : "OFF");
}

void on_loc_click(lv_event_t* e) {
    fcu_state.loc_active = !fcu_state.loc_active;
    update_led_state(led_loc, fcu_state.loc_active);
    Serial.printf("[FCU] LOC: %s\n", fcu_state.loc_active ? "ON" : "OFF");
}

void on_appr_click(lv_event_t* e) {
    fcu_state.appr_active = !fcu_state.appr_active;
    update_led_state(led_appr, fcu_state.appr_active);
    Serial.printf("[FCU] APPR: %s\n", fcu_state.appr_active ? "ON" : "OFF");
}

void on_exped_click(lv_event_t* e) {
    fcu_state.exped_active = !fcu_state.exped_active;
    update_led_state(led_exped, fcu_state.exped_active);
    Serial.printf("[FCU] EXPED: %s\n", fcu_state.exped_active ? "ON" : "OFF");
}

// ==================== MAIN CREATE FUNCTION ====================

lv_obj_t* a320_autopilot_create(lv_obj_t* parent) {
    Serial.println("[A320 FCU] Creating Flight Control Unit panel...");
    
    // Main panel container
    lv_obj_t* panel = lv_obj_create(parent);
    lv_obj_set_size(panel, 800, 480);
    lv_obj_set_style_bg_color(panel, lv_color_hex(COL_PANEL_BG), 0);
    lv_obj_set_style_border_width(panel, 0, 0);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    
    // ========== LCD DISPLAY AREA (Top 110px) ==========
    lv_obj_t* lcd_area = lv_obj_create(panel);
    lv_obj_set_size(lcd_area, 800, 110);
    lv_obj_set_pos(lcd_area, 0, 0);
    lv_obj_set_style_bg_color(lcd_area, lv_color_hex(COL_LCD_BG), 0);
    lv_obj_set_style_border_width(lcd_area, 0, 0);
    lv_obj_set_style_pad_all(lcd_area, 0, 0);
    lv_obj_set_style_radius(lcd_area, 0, 0);
    lv_obj_set_style_shadow_width(lcd_area, 10, 0);
    lv_obj_set_style_shadow_opa(lcd_area, LV_OPA_50, 0);
    lv_obj_set_flex_flow(lcd_area, LV_FLEX_FLOW_ROW);
    
    // Display segments
    lbl_spd_value = create_lcd_display(lcd_area, "SPD", "MACH", "250", 170, &dot_spd);
    lbl_hdg_value = create_lcd_display(lcd_area, "HDG", "TRK", "360", 160, &dot_hdg);
    lbl_alt_value = create_lcd_display(lcd_area, "LAT", "ALT", "30500", 230, &dot_alt);
    lbl_vs_value = create_lcd_display(lcd_area, "LVL/CH", "V/S", "0", 140, nullptr);
    create_lcd_display(lcd_area, nullptr, "FPA", "", 100, nullptr);
    
    // Show managed dots by default
    if (dot_spd) lv_obj_clear_flag(dot_spd, LV_OBJ_FLAG_HIDDEN);
    if (dot_hdg) lv_obj_clear_flag(dot_hdg, LV_OBJ_FLAG_HIDDEN);
    if (dot_alt) lv_obj_clear_flag(dot_alt, LV_OBJ_FLAG_HIDDEN);
    
    // ========== VERTICAL DIVIDERS ==========
    create_divider(panel, 170);
    create_divider(panel, 330);
    create_divider(panel, 560);
    create_divider(panel, 700);
    
    // ========== CONTROLS AREA ==========
    int knob_y = 240;
    
    // === COLUMN 1: SPD KNOB + LOC BUTTON ===
    knob_spd = ui_create_fcu_knob(panel, "SPD", "MACH", 100, 360, 1, fcu_state.spd, false);
    lv_obj_set_pos(knob_spd->container, 42, 145);
    ui_fcu_knob_set_callback(knob_spd, on_spd_change, on_spd_push, on_spd_pull);
    
    btn_loc = create_korry_button(panel, "LOC", fcu_state.loc_active, &led_loc);
    lv_obj_set_pos(btn_loc, 50, 365);
    lv_obj_add_event_cb(btn_loc, on_loc_click, LV_EVENT_CLICKED, nullptr);
    
    // === COLUMN 2: HDG KNOB ===
    knob_hdg = ui_create_fcu_knob(panel, "HDG", "TRK", 0, 359, 1, fcu_state.hdg, false);
    lv_obj_set_pos(knob_hdg->container, 207, 145);
    ui_fcu_knob_set_callback(knob_hdg, on_hdg_change, on_hdg_push, on_hdg_pull);
    
    // === COLUMN 3: AP MASTER SECTION ===
    // HDG V/S / TRK FPA label
    lv_obj_t* mode_label = lv_label_create(panel);
    lv_label_set_text(mode_label, "HDG V/S\nTRK FPA");
    lv_obj_set_style_text_color(mode_label, lv_color_hex(COL_LABEL), 0);
    lv_obj_set_style_text_font(mode_label, &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_align(mode_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(mode_label, 410, 135);
    
    // AP1 and AP2 buttons (side by side)
    btn_ap1 = create_korry_button(panel, "AP1", fcu_state.ap1_active, &led_ap1);
    lv_obj_set_pos(btn_ap1, 380, 210);
    lv_obj_add_event_cb(btn_ap1, on_ap1_click, LV_EVENT_CLICKED, nullptr);
    
    btn_ap2 = create_korry_button(panel, "AP2", fcu_state.ap2_active, &led_ap2);
    lv_obj_set_pos(btn_ap2, 460, 210);
    lv_obj_add_event_cb(btn_ap2, on_ap2_click, LV_EVENT_CLICKED, nullptr);
    
    // A/THR button
    btn_athr = create_korry_button(panel, "A/THR", fcu_state.athr_active, &led_athr);
    lv_obj_set_size(btn_athr, 90, 50);
    lv_obj_set_pos(btn_athr, 400, 275);
    lv_obj_add_event_cb(btn_athr, on_athr_click, LV_EVENT_CLICKED, nullptr);
    
    // === COLUMN 4: ALT KNOB + EXPED BUTTON ===
    // "100 ALT 1000" label above knob
    lv_obj_t* alt_label = lv_label_create(panel);
    lv_label_set_text(alt_label, "100 ALT 1000");
    lv_obj_set_style_text_color(alt_label, lv_color_hex(COL_LABEL), 0);
    lv_obj_set_style_text_font(alt_label, &lv_font_montserrat_10, 0);
    lv_obj_set_pos(alt_label, 590, 128);
    
    knob_alt = ui_create_fcu_knob(panel, nullptr, nullptr, 0, 50000, 100, fcu_state.alt, true);
    lv_obj_set_pos(knob_alt->container, 577, 155);
    ui_fcu_knob_set_callback(knob_alt, on_alt_change, nullptr, nullptr);
    
    // METRIC ALT button (small round button)
    lv_obj_t* btn_metric = lv_btn_create(panel);
    lv_obj_set_size(btn_metric, 50, 50);
    lv_obj_set_pos(btn_metric, 640, 220);
    lv_obj_set_style_radius(btn_metric, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(btn_metric, lv_color_hex(0x2a2a2a), 0);
    lv_obj_set_style_border_width(btn_metric, 1, 0);
    lv_obj_set_style_border_color(btn_metric, lv_color_hex(0x555555), 0);
    
    lv_obj_t* metric_lbl = lv_label_create(btn_metric);
    lv_label_set_text(metric_lbl, "METRIC\nALT");
    lv_obj_set_style_text_color(metric_lbl, lv_color_hex(COL_LABEL), 0);
    lv_obj_set_style_text_font(metric_lbl, &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_align(metric_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(metric_lbl);
    
    // EXPED button
    btn_exped = create_korry_button(panel, "EXPED", fcu_state.exped_active, &led_exped);
    lv_obj_set_size(btn_exped, 80, 50);
    lv_obj_set_pos(btn_exped, 585, 365);
    lv_obj_add_event_cb(btn_exped, on_exped_click, LV_EVENT_CLICKED, nullptr);
    
    // === COLUMN 5: V/S KNOB + APPR BUTTON ===
    knob_vs = ui_create_fcu_knob(panel, "V/S", nullptr, -6000, 6000, 100, fcu_state.vs, false);
    lv_obj_set_pos(knob_vs->container, 707, 145);
    ui_fcu_knob_set_callback(knob_vs, on_vs_change, nullptr, nullptr);
    
    btn_appr = create_korry_button(panel, "APPR", fcu_state.appr_active, &led_appr);
    lv_obj_set_pos(btn_appr, 715, 365);
    lv_obj_add_event_cb(btn_appr, on_appr_click, LV_EVENT_CLICKED, nullptr);
    
    // ========== BOTTOM BAR ==========
    bottom_bar_t* bottom_bar = ui_create_bottom_bar(panel);
    ui_bottom_bar_set_panel(bottom_bar, "AUTOPILOT");
    ui_bottom_bar_set_aircraft(bottom_bar, "A320");
    ui_bottom_bar_set_connection(bottom_bar, true);
    
    Serial.println("[A320 FCU] ✓ Flight Control Unit created successfully");
    
    return panel;
}
