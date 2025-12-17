/**
 * @file a320_overhead.cpp
 * @brief A320 Overhead Panel - Dark Cockpit Implementation with Label Mapping
 * @version 5.0
 * @date 2024
 * 
 * Implements Airbus "Dark Cockpit" philosophy:
 * - Normal operation = All lights OFF (dark)
 * - Lights only appear when attention is needed
 * 
 * BUTTON LABEL MAPPING:
 * ---------------------
 * Python sends: top_color, bot_color (0-4)
 * ESP32 maps to specific text labels based on button type:
 * 
 * BAT1/BAT2:
 *   top_color -> "FAULT" (amber if 1, dark if 0)
 *   bot_color -> "OFF" (white if 4, dark if 0)
 * 
 * EXT_PWR:
 *   top_color -> "AVAIL" (green if 2, dark if 0)
 *   bot_color -> "ON" (white if 4, dark if 0)
 * 
 * FUEL_L1/L2/CTR1/CTR2/R1/R2:
 *   top_color -> "FAULT" (amber if 1, dark if 0)
 *   bot_color -> "OFF" (white if 4, dark if 0)
 * 
 * APU_MST/APU_BLEED:
 *   top_color -> "FAULT" (amber if 1, dark if 0)
 *   bot_color -> "ON" (cyan if 3, dark if 0)
 * 
 * APU_STRT:
 *   top_color -> "AVAIL" (green if 2, dark if 0)
 *   bot_color -> "ON" (cyan if 3, dark if 0)
 * 
 * PACK1/PACK2:
 *   top_color -> "FAULT" (amber if 1, dark if 0)
 *   bot_color -> "OFF" (white if 4, dark if 0)
 * 
 * WING_ICE/ENG1_ICE/ENG2_ICE:
 *   top_color -> "FAULT" (amber if 1, dark if 0)
 *   bot_color -> "ON" (cyan if 3, dark if 0)
 * 
 * OXYGEN:
 *   bot_color -> "ON" (white if 4, dark if 0)
 * 
 * GPWS:
 *   top_color -> "FAULT" (amber if 1, dark if 0)
 *   bot_color -> "OFF" (white if 4, dark if 0)
 */

#include "a320/a320_overhead.h"
#include "ui_components.h"
#include <Arduino.h>
#include <ArduinoJson.h>

// ==================== COLORS ====================
#define COL_PANEL_BG    0x2e3440
#define COL_BOX_BG      0x1a1f28
#define COL_BORDER      0x4c566a
#define COL_TEXT_STD    0xd1d5db
#define COL_BTN_OFF     0x0a0a0a   // Button body
#define COL_BTN_BORDER  0x000000
#define COL_TXT_DARK    0x444444   // Dim text (invisible/off)
#define COL_TXT_PANEL   0xd1d5db

#define COL_AMBER       0xff9500   // FAULT
#define COL_GREEN       0x00c800   // AVAIL
#define COL_CYAN        0x00ffff   // ON
#define COL_WHITE       0xffffff   // OFF/Manual

// ==================== BUTTON STRUCTURE ====================
typedef struct {
    lv_obj_t* container;        // Button object
    lv_obj_t* top_label;        // Top text (FAULT/AVAIL)
    lv_obj_t* bot_label;        // Bottom text (OFF/ON)
    overhead_btn_id_t id;       // Button ID
    text_color_t top_color;     // Current top color
    text_color_t bot_color;     // Current bottom color
} overhead_button_t;

// ==================== STATE ====================
static lv_obj_t* page1_cont = nullptr;
static lv_obj_t* page2_cont = nullptr;
static lv_obj_t* main_panel = nullptr;
static overhead_button_t buttons[BTN_COUNT];
static overhead_button_callback_t button_callback = nullptr;

static lv_style_t style_korry;
static lv_style_t style_label_panel;
static lv_style_t style_label_inside;
static bool styles_initialized = false;

// ==================== BUTTON NAME MAPPING ====================
static const char* button_names[] = {
    "GPWS", "OXYGEN", "BAT1", "BAT2", "EXT_PWR",
    "FUEL_L1", "FUEL_L2", "FUEL_CTR1", "FUEL_CTR2", "FUEL_R1", "FUEL_R2",
    "APU_MST", "APU_STRT", "APU_BLEED",
    "PACK1", "PACK2", "WING_ICE", "ENG1_ICE", "ENG2_ICE"
};


// ==================== COLOR CONVERSION ====================
lv_color_t get_lv_color(text_color_t color) {
    switch (color) {
        case TEXT_COLOR_AMBER:  return lv_color_hex(COL_AMBER);
        case TEXT_COLOR_GREEN:  return lv_color_hex(COL_GREEN);
        case TEXT_COLOR_CYAN:   return lv_color_hex(COL_CYAN);
        case TEXT_COLOR_WHITE:  return lv_color_hex(COL_WHITE);
        default:                return lv_color_hex(COL_TXT_DARK); // Dark/Off
    }
}

// ==================== SEND BUTTON PRESS ====================
void send_button_press(overhead_btn_id_t btn_id) {
    if (btn_id >= BTN_COUNT) return;
    
    StaticJsonDocument<128> doc;
    doc["event"] = "BUTTON_PRESS";
    doc["button_id"] = button_names[btn_id];
    doc["timestamp"] = millis();
    
    serializeJson(doc, Serial);
    Serial.println();
    
    Serial.printf("[OVERHEAD] Button pressed: %s\n", button_names[btn_id]);
}

// ==================== STYLE INITIALIZATION ====================
void init_overhead_styles(void) {
    if (styles_initialized) return;
    
    lv_style_init(&style_korry);
    lv_style_set_bg_color(&style_korry, lv_color_hex(COL_BTN_OFF));
    lv_style_set_border_color(&style_korry, lv_color_hex(COL_BTN_BORDER));
    lv_style_set_border_width(&style_korry, 2);
    lv_style_set_radius(&style_korry, 4);
    lv_style_set_shadow_width(&style_korry, 4);
    lv_style_set_shadow_color(&style_korry, lv_color_black());
    lv_style_set_shadow_opa(&style_korry, LV_OPA_50);
    lv_style_set_pad_all(&style_korry, 0);
    
    lv_style_init(&style_label_panel);
    lv_style_set_text_color(&style_label_panel, lv_color_hex(COL_TXT_PANEL));
    lv_style_set_text_font(&style_label_panel, &lv_font_montserrat_10);
    lv_style_set_text_align(&style_label_panel, LV_TEXT_ALIGN_CENTER);
    
    lv_style_init(&style_label_inside);
    lv_style_set_text_font(&style_label_inside, &lv_font_montserrat_10);
    lv_style_set_text_align(&style_label_inside, LV_TEXT_ALIGN_CENTER);
    
    styles_initialized = true;
}

void create_panel_box(lv_obj_t* parent, int x, int y, int w, int h, const char* title) {
    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, w, h);
    lv_obj_set_style_bg_color(box, lv_color_hex(COL_BOX_BG), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_30, 0);
    lv_obj_set_style_border_color(box, lv_color_hex(COL_BORDER), 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 8, 0);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t* lbl = lv_label_create(parent);
    lv_label_set_text(lbl, title);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(COL_TEXT_STD), 0);
    lv_obj_set_style_bg_color(lbl, lv_color_hex(COL_PANEL_BG), 0);
    lv_obj_set_style_bg_opa(lbl, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(lbl, 4, 0);
    lv_obj_set_pos(lbl, x + 12, y - 7);
}

void create_divider(lv_obj_t* parent, int x, int y, int height) {
    lv_obj_t* line = lv_obj_create(parent);
    lv_obj_set_size(line, 1, height);
    lv_obj_set_pos(line, x, y);
    lv_obj_set_style_bg_color(line, lv_color_hex(COL_BORDER), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_40, 0);
    lv_obj_set_style_border_width(line, 0, 0);
}

// ==================== BUTTON PRESS CALLBACK ====================
void button_press_cb(lv_event_t* e) {
    overhead_btn_id_t btn_id = (overhead_btn_id_t)(intptr_t)lv_event_get_user_data(e);
    send_button_press(btn_id);
    if (button_callback) {
        button_callback(btn_id);
    }
}

// ==================== UPDATE BUTTON APPEARANCE (DARK COCKPIT) ====================
/**
 * @brief Updates button label colors based on Python command
 * 
 * Python sends color codes (0-4) which map to specific meanings:
 * - 0 = TEXT_COLOR_OFF (dark/invisible)
 * - 1 = TEXT_COLOR_AMBER (fault)
 * - 2 = TEXT_COLOR_GREEN (available)
 * - 3 = TEXT_COLOR_CYAN (on)
 * - 4 = TEXT_COLOR_WHITE (off/manual)
 * 
 * The ESP32 doesn't need to know the label meanings - it just
 * applies the color to the top and bottom labels as instructed.
 */
void update_button_appearance(overhead_button_t* btn, text_color_t top_color, text_color_t bot_color) {
    if (!btn || !btn->top_label || !btn->bot_label) return;
    
    btn->top_color = top_color;
    btn->bot_color = bot_color;
    
    // Update top label color
    lv_obj_set_style_text_color(btn->top_label, get_lv_color(top_color), 0);
    
    // Update bottom label color
    lv_obj_set_style_text_color(btn->bot_label, get_lv_color(bot_color), 0);
}

// ==================== BUTTON CREATION ====================
void create_btn(lv_obj_t* parent, int x, int y, const char* title,
                const char* top_text, const char* bot_text,
                overhead_btn_id_t btn_id) {
    // Panel label
    if (title) {
        lv_obj_t* lbl = lv_label_create(parent);
        lv_label_set_text(lbl, title);
        lv_obj_add_style(lbl, &style_label_panel, 0);
        lv_obj_set_width(lbl, 80);
        lv_obj_set_pos(lbl, x - 6, y - 14);
    }
    
    // Button container
    lv_obj_t* btn = lv_btn_create(parent);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, 68, 68);
    lv_obj_add_style(btn, &style_korry, 0);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(btn, button_press_cb, LV_EVENT_CLICKED, (void*)(intptr_t)btn_id);
    
    // Separator line
    lv_obj_t* line = lv_obj_create(btn);
    lv_obj_set_size(line, 64, 2);
    lv_obj_align(line, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(line, lv_color_hex(0x000000), 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE);
    
    // Top text
    lv_obj_t* l_top = nullptr;
    if (top_text) {
        l_top = lv_label_create(btn);
        lv_label_set_text(l_top, top_text);
        lv_obj_add_style(l_top, &style_label_inside, 0);
        lv_obj_align(l_top, LV_ALIGN_TOP_MID, 0, 8);
    }
    
    // Bottom text
    lv_obj_t* l_bot = nullptr;
    if (bot_text) {
        l_bot = lv_label_create(btn);
        lv_label_set_text(l_bot, bot_text);
        lv_obj_add_style(l_bot, &style_label_inside, 0);
        lv_obj_align(l_bot, LV_ALIGN_BOTTOM_MID, 0, -8);
    }
    
    // Store button data
    if (btn_id < BTN_COUNT) {
        buttons[btn_id].container = btn;
        buttons[btn_id].top_label = l_top;
        buttons[btn_id].bot_label = l_bot;
        buttons[btn_id].id = btn_id;
        // Initialize to DARK (normal operation)
        update_button_appearance(&buttons[btn_id], TEXT_COLOR_OFF, TEXT_COLOR_OFF);
    }
}

// ==================== PAGE BUILDERS ====================
void build_systems_page(lv_obj_t* parent) {
    page1_cont = lv_obj_create(parent);
    lv_obj_set_size(page1_cont, 800, 420);
    lv_obj_set_pos(page1_cont, 0, 0);
    lv_obj_set_style_bg_opa(page1_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(page1_cont, 0, 0);
    lv_obj_set_style_pad_all(page1_cont, 0, 0);
    lv_obj_clear_flag(page1_cont, LV_OBJ_FLAG_SCROLLABLE);
    
    // ROW 1
    create_panel_box(page1_cont, 15, 15, 240, 125, "ADIRS");
    lv_obj_t* ir_label = lv_label_create(page1_cont);
    lv_label_set_text(ir_label, "IR 1");
    lv_obj_set_style_text_color(ir_label, lv_color_hex(COL_TEXT_STD), 0);
    lv_obj_set_style_text_font(ir_label, &lv_font_montserrat_10, 0);
    lv_obj_set_pos(ir_label, 110, 35);
    
    static const char* ir_labels[] = {"OFF", "NAV", "ATT"};
    pointer_knob_t* ir_knob = ui_create_pointer_knob(page1_cont, "IR MODE", ir_labels, 3, 1);
    lv_obj_set_pos(ir_knob->container, 100, 55);
    
    create_panel_box(page1_cont, 275, 15, 215, 125, "CALLS & OXY");
    create_btn(page1_cont, 295, 50, "GPWS", "FLAP 3", "", BTN_GPWS);
    create_btn(page1_cont, 395, 50, "OXYGEN", "", "ON", BTN_OXYGEN);
    
    create_panel_box(page1_cont, 510, 15, 275, 125, "ELEC");
    create_btn(page1_cont, 530, 50, "BAT 1", "FAULT", "OFF", BTN_BAT1);
    create_btn(page1_cont, 615, 50, "BAT 2", "FAULT", "OFF", BTN_BAT2);
    create_btn(page1_cont, 700, 50, "EXT PWR", "AVAIL", "ON", BTN_EXT_PWR);
    
    // ROW 2 - FUEL PUMPS (DARK COCKPIT EXAMPLE)
    create_panel_box(page1_cont, 15, 155, 505, 125, "FUEL PUMPS");
    create_btn(page1_cont, 40, 190, "L1", "FAULT", "OFF", BTN_FUEL_L1);
    create_btn(page1_cont, 120, 190, "L2", "FAULT", "OFF", BTN_FUEL_L2);
    create_divider(page1_cont, 200, 175, 90);
    create_btn(page1_cont, 220, 190, "CTR1", "FAULT", "OFF", BTN_FUEL_CTR1);
    create_btn(page1_cont, 300, 190, "CTR2", "FAULT", "OFF", BTN_FUEL_CTR2);
    create_divider(page1_cont, 380, 175, 90);
    create_btn(page1_cont, 400, 190, "R1", "FAULT", "OFF", BTN_FUEL_R1);
    create_btn(page1_cont, 480, 190, "R2", "FAULT", "OFF", BTN_FUEL_R2);
    
    create_panel_box(page1_cont, 540, 155, 245, 125, "APU");
    create_btn(page1_cont, 560, 190, "MST SW", "FAULT", "ON", BTN_APU_MST);
    create_btn(page1_cont, 645, 190, "START", "AVAIL", "ON", BTN_APU_STRT);
    create_btn(page1_cont, 730, 190, "BLEED", "FAULT", "ON", BTN_APU_BLEED);
    
    // ROW 3
    create_panel_box(page1_cont, 15, 295, 395, 115, "AIR COND");
    create_btn(page1_cont, 110, 325, "PACK 1", "FAULT", "OFF", BTN_PACK1);
    create_btn(page1_cont, 260, 325, "PACK 2", "FAULT", "OFF", BTN_PACK2);
    
    create_panel_box(page1_cont, 430, 295, 355, 115, "ANTI ICE");
    create_btn(page1_cont, 460, 325, "WING", "FAULT", "ON", BTN_WING_ICE);
    create_btn(page1_cont, 580, 325, "ENG 1", "FAULT", "ON", BTN_ENG1_ICE);
    create_btn(page1_cont, 700, 325, "ENG 2", "FAULT", "ON", BTN_ENG2_ICE);
}

void build_lights_page(lv_obj_t* parent) {
    page2_cont = lv_obj_create(parent);
    lv_obj_set_size(page2_cont, 800, 420);
    lv_obj_set_pos(page2_cont, 0, 0);
    lv_obj_set_style_bg_opa(page2_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(page2_cont, 0, 0);
    lv_obj_set_style_pad_all(page2_cont, 0, 0);
    lv_obj_clear_flag(page2_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(page2_cont, LV_OBJ_FLAG_HIDDEN);
    
    create_panel_box(page2_cont, 15, 15, 770, 180, "EXTERIOR LIGHTS");
    
    silver_toggle_t* tog_strobe = ui_create_silver_toggle(page2_cont, "STROBE", 3, 1);
    lv_obj_set_pos(tog_strobe->container, 60, 50);
    
    silver_toggle_t* tog_beacon = ui_create_silver_toggle(page2_cont, "BEACON", 3, 1);
    lv_obj_set_pos(tog_beacon->container, 160, 50);
    
    silver_toggle_t* tog_wing = ui_create_silver_toggle(page2_cont, "WING", 3, 1);
    lv_obj_set_pos(tog_wing->container, 260, 50);
    
    silver_toggle_t* tog_nav = ui_create_silver_toggle(page2_cont, "NAV LOGO", 3, 1);
    lv_obj_set_pos(tog_nav->container, 360, 50);
    
    create_divider(page2_cont, 430, 35, 140);
    
    silver_toggle_t* tog_rwy = ui_create_silver_toggle(page2_cont, "RWY TURN", 3, 1);
    lv_obj_set_pos(tog_rwy->container, 470, 50);
    
    silver_toggle_t* tog_land_l = ui_create_silver_toggle(page2_cont, "LAND L", 3, 1);
    lv_obj_set_pos(tog_land_l->container, 570, 50);
    
    silver_toggle_t* tog_nose = ui_create_silver_toggle(page2_cont, "NOSE", 3, 1);
    lv_obj_set_pos(tog_nose->container, 660, 50);
    
    silver_toggle_t* tog_land_r = ui_create_silver_toggle(page2_cont, "LAND R", 3, 1);
    lv_obj_set_pos(tog_land_r->container, 750, 50);
    
    create_panel_box(page2_cont, 15, 215, 495, 195, "SIGNS");
    
    silver_toggle_t* tog_seat = ui_create_silver_toggle(page2_cont, "SEAT BELTS", 3, 1);
    lv_obj_set_pos(tog_seat->container, 100, 270);
    
    silver_toggle_t* tog_smoke = ui_create_silver_toggle(page2_cont, "NO SMOKING", 3, 1);
    lv_obj_set_pos(tog_smoke->container, 260, 270);
    
    silver_toggle_t* tog_exit = ui_create_silver_toggle(page2_cont, "EMER EXIT", 3, 1);
    lv_obj_set_pos(tog_exit->container, 410, 270);
    
    create_panel_box(page2_cont, 530, 215, 255, 195, "MISC");
    
    static const char* wiper_labels[] = {"OFF", "SLOW", "FAST"};
    pointer_knob_t* wiper = ui_create_pointer_knob(page2_cont, "WIPER", wiper_labels, 3, 1);
    lv_obj_set_pos(wiper->container, 560, 250);
}

void overhead_page_switch_cb(lv_event_t* e) {
    uint8_t page_id = (uint8_t)(intptr_t)lv_event_get_user_data(e);
    a320_overhead_switch_page(page_id);
}

// ==================== PUBLIC API ====================
lv_obj_t* a320_overhead_create(lv_obj_t* parent) {
    Serial.println("[A320 OVERHEAD] Creating overhead panel with Dark Cockpit logic...");
    
    memset(buttons, 0, sizeof(buttons));
    init_overhead_styles();
    
    main_panel = lv_obj_create(parent);
    lv_obj_set_size(main_panel, 800, 480);
    lv_obj_set_style_bg_color(main_panel, lv_color_hex(COL_PANEL_BG), 0);
    lv_obj_set_style_border_width(main_panel, 0, 0);
    lv_obj_set_style_pad_all(main_panel, 0, 0);
    lv_obj_clear_flag(main_panel, LV_OBJ_FLAG_SCROLLABLE);
    
    build_systems_page(main_panel);
    build_lights_page(main_panel);
    
    bottom_bar_t* bottom_bar = ui_create_bottom_bar(main_panel);
    ui_bottom_bar_set_panel(bottom_bar, "OVERHEAD");
    ui_bottom_bar_set_aircraft(bottom_bar, "A320");
    ui_bottom_bar_set_connection(bottom_bar, true);
    
    lv_obj_t* btn_sys = lv_btn_create(bottom_bar->container);
    lv_obj_set_size(btn_sys, 80, 40);
    lv_obj_set_pos(btn_sys, 10, 10);
    lv_obj_set_style_radius(btn_sys, 6, 0);
    lv_obj_set_style_bg_color(btn_sys, lv_color_hex(0x4a5a6a), 0);
    lv_obj_t* lbl_sys = lv_label_create(btn_sys);
    lv_label_set_text(lbl_sys, LV_SYMBOL_LEFT " SYS");
    lv_obj_center(lbl_sys);
    lv_obj_add_event_cb(btn_sys, overhead_page_switch_cb, LV_EVENT_CLICKED, (void*)1);
    
    lv_obj_t* btn_lts = lv_btn_create(bottom_bar->container);
    lv_obj_set_size(btn_lts, 80, 40);
    lv_obj_set_pos(btn_lts, 380, 10);
    lv_obj_set_style_radius(btn_lts, 6, 0);
    lv_obj_set_style_bg_color(btn_lts, lv_color_hex(0x4a5a6a), 0);
    lv_obj_t* lbl_lts = lv_label_create(btn_lts);
    lv_label_set_text(lbl_lts, "LTS " LV_SYMBOL_RIGHT);
    lv_obj_center(lbl_lts);
    lv_obj_add_event_cb(btn_lts, overhead_page_switch_cb, LV_EVENT_CLICKED, (void*)2);
    
    Serial.println("[A320 OVERHEAD] ✓ Panel created - All buttons initialized to DARK");
    return main_panel;
}

void a320_overhead_switch_page(uint8_t page_id) {
    if (!page1_cont || !page2_cont) return;
    
    if (page_id == 1) {
        lv_obj_clear_flag(page1_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(page2_cont, LV_OBJ_FLAG_HIDDEN);
        Serial.println("[OVERHEAD] → SYSTEMS page");
    } else if (page_id == 2) {
        lv_obj_add_flag(page1_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(page2_cont, LV_OBJ_FLAG_HIDDEN);
        Serial.println("[OVERHEAD] → LIGHTS page");
    }
}

void a320_overhead_update_button(overhead_btn_id_t btn_id,
                                   text_color_t top_color,
                                   text_color_t bot_color) {
    if (btn_id >= BTN_COUNT) {
        Serial.printf("[OVERHEAD] ERROR: Invalid button ID: %d\n", btn_id);
        return;
    }
    
    update_button_appearance(&buttons[btn_id], top_color, bot_color);
    
    // Debug logging
    Serial.printf("[OVERHEAD] %s: TOP=%d BOT=%d\n",
                  button_names[btn_id], top_color, bot_color);
}

void a320_overhead_set_button_callback(overhead_button_callback_t callback) {
    button_callback = callback;
}

void a320_overhead_cleanup(void) {
    memset(buttons, 0, sizeof(buttons));
    page1_cont = nullptr;
    page2_cont = nullptr;
    main_panel = nullptr;
    button_callback = nullptr;
}
