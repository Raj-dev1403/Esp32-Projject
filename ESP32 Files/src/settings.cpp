/**
 * @file settings.cpp
 * @brief Settings Page Implementation
 * @version 1.0
 * @date 2024
 */

#include "settings.h"
#include <Arduino.h>
#include <string.h>

// -----------------------------------------
// CONFIGURATION
// -----------------------------------------

#define COLOR_BG         0x0f172a
#define COLOR_PANEL_BG   0x1e293b
#define COLOR_BORDER     0x334155
#define COLOR_TEXT       0x9ca3af
#define COLOR_TEXT_HI    0xffffff
#define COLOR_ACCENT     0x06b6d4  // Cyan
#define COLOR_GREEN      0x10b981
#define COLOR_INPUT_BG   0x0f172a

#define MAX_INPUT_LEN    16

// -----------------------------------------
// PRIVATE VARIABLES
// -----------------------------------------

static lv_obj_t* settings_screen = NULL;
static lv_obj_t* ip_input = NULL;
static lv_obj_t* port_input = NULL;
static lv_obj_t* connect_btn = NULL;
static lv_obj_t* status_label = NULL;

static connection_config_t current_config;
static connect_callback_t connect_callback = NULL;

// Keyboard
static lv_obj_t* keyboard = NULL;
static lv_obj_t* active_textarea = NULL;

// Styles
static lv_style_t style_screen;
static lv_style_t style_panel;
static lv_style_t style_input;
static lv_style_t style_btn;
static lv_style_t style_btn_green;
static bool styles_initialized = false;

// -----------------------------------------
// CONFIGURATION MANAGEMENT
// -----------------------------------------

static void init_default_config() {
    strcpy(current_config.ip, "192.168.1.100");
    strcpy(current_config.port, "5000");
}

static void load_config_from_storage() {
    // TODO: Load from EEPROM/NVS
    // For now, use defaults
    init_default_config();
}

static void save_config_to_storage() {
    // TODO: Save to EEPROM/NVS
    Serial.printf("[SETTINGS] Config saved - IP: %s, Port: %s\n", 
                  current_config.ip, current_config.port);
}

// -----------------------------------------
// STYLE INITIALIZATION
// -----------------------------------------

static void init_styles() {
    if (styles_initialized) return;
    
    // Screen style
    lv_style_init(&style_screen);
    lv_style_set_bg_color(&style_screen, lv_color_hex(COLOR_BG));
    lv_style_set_pad_all(&style_screen, 0);
    lv_style_set_border_width(&style_screen, 0);
    
    // Panel style
    lv_style_init(&style_panel);
    lv_style_set_bg_color(&style_panel, lv_color_hex(COLOR_PANEL_BG));
    lv_style_set_bg_opa(&style_panel, LV_OPA_50);
    lv_style_set_border_color(&style_panel, lv_color_hex(COLOR_BORDER));
    lv_style_set_border_width(&style_panel, 1);
    lv_style_set_border_opa(&style_panel, LV_OPA_50);
    lv_style_set_radius(&style_panel, 16);
    lv_style_set_pad_all(&style_panel, 32);
    lv_style_set_shadow_width(&style_panel, 20);
    lv_style_set_shadow_color(&style_panel, lv_color_black());
    lv_style_set_shadow_opa(&style_panel, LV_OPA_50);
    
    // Input style
    lv_style_init(&style_input);
    lv_style_set_bg_color(&style_input, lv_color_hex(COLOR_INPUT_BG));
    lv_style_set_border_color(&style_input, lv_color_hex(COLOR_BORDER));
    lv_style_set_border_width(&style_input, 1);
    lv_style_set_border_opa(&style_input, LV_OPA_30);
    lv_style_set_radius(&style_input, 8);
    lv_style_set_text_color(&style_input, lv_color_hex(COLOR_TEXT_HI));
    lv_style_set_pad_all(&style_input, 12);
    
    // Button style
    lv_style_init(&style_btn);
    lv_style_set_bg_color(&style_btn, lv_color_hex(COLOR_ACCENT));
    lv_style_set_border_width(&style_btn, 0);
    lv_style_set_radius(&style_btn, 8);
    lv_style_set_text_color(&style_btn, lv_color_black());
    lv_style_set_text_font(&style_btn, &lv_font_montserrat_16);
    
    // Green button (saved state)
    lv_style_init(&style_btn_green);
    lv_style_set_bg_color(&style_btn_green, lv_color_hex(COLOR_GREEN));
    
    styles_initialized = true;
}

// -----------------------------------------
// EVENT CALLBACKS
// -----------------------------------------

static void keyboard_event_cb(lv_event_t* e) {
    lv_obj_t* kb = lv_event_get_target(e);
    lv_keyboard_def_event_cb(e);
    
    if (lv_keyboard_get_selected_btn(kb) == LV_BTNMATRIX_BTN_NONE) {
        return;
    }
    
    const char* txt = lv_keyboard_get_btn_text(kb, lv_keyboard_get_selected_btn(kb));
    
    if (strcmp(txt, LV_SYMBOL_OK) == 0 || strcmp(txt, "Enter") == 0) {
        // Hide keyboard
        if (keyboard) {
            lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
            active_textarea = NULL;
        }
    }
}

static void textarea_focus_cb(lv_event_t* e) {
    lv_obj_t* ta = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    
    if (code == LV_EVENT_FOCUSED) {
        active_textarea = ta;
        if (keyboard) {
            lv_keyboard_set_textarea(keyboard, ta);
            lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void connect_btn_cb(lv_event_t* e) {
    // Get values from inputs
    const char* ip = lv_textarea_get_text(ip_input);
    const char* port = lv_textarea_get_text(port_input);
    
    // Update config
    strncpy(current_config.ip, ip, sizeof(current_config.ip) - 1);
    strncpy(current_config.port, port, sizeof(current_config.port) - 1);
    
    // Save to storage
    save_config_to_storage();
    
    // Update button to show "SAVED"
    lv_obj_t* label = lv_obj_get_child(connect_btn, 0);
    lv_label_set_text(label, "SAVED!");
    lv_obj_add_style(connect_btn, &style_btn_green, 0);
    
    // Reset after 2 seconds
    lv_timer_t* timer = lv_timer_create([](lv_timer_t* timer) {
        lv_obj_t* btn = (lv_obj_t*)timer->user_data;
        lv_obj_t* label = lv_obj_get_child(btn, 0);
        lv_label_set_text(label, "CONNECT");
        lv_obj_remove_style(btn, &style_btn_green, 0);
        lv_timer_del(timer);
    }, 2000, connect_btn);
    lv_timer_set_repeat_count(timer, 1);
    
    // Call callback if set
    if (connect_callback) {
        connect_callback(&current_config);
    }
    
    Serial.printf("[SETTINGS] Connect pressed - IP: %s, Port: %s\n", ip, port);
}

// -----------------------------------------
// UI CREATION
// -----------------------------------------

static lv_obj_t* create_label(lv_obj_t* parent, const char* text) {
    lv_obj_t* label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(0x94a3b8), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    return label;
}

static lv_obj_t* create_input(lv_obj_t* parent, const char* placeholder, const char* initial_value) {
    lv_obj_t* ta = lv_textarea_create(parent);
    lv_obj_set_width(ta, LV_PCT(100));
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_max_length(ta, MAX_INPUT_LEN);
    lv_textarea_set_placeholder_text(ta, placeholder);
    lv_textarea_set_text(ta, initial_value);
    lv_obj_add_style(ta, &style_input, 0);
    lv_obj_set_style_text_font(ta, &lv_font_montserrat_14, 0);
    
    // Focus border style
    static lv_style_t style_input_focused;
    static bool focused_style_init = false;
    if (!focused_style_init) {
        lv_style_init(&style_input_focused);
        lv_style_set_border_color(&style_input_focused, lv_color_hex(COLOR_ACCENT));
        lv_style_set_border_opa(&style_input_focused, LV_OPA_COVER);
        focused_style_init = true;
    }
    lv_obj_add_style(ta, &style_input_focused, LV_STATE_FOCUSED);
    
    lv_obj_add_event_cb(ta, textarea_focus_cb, LV_EVENT_FOCUSED, NULL);
    
    return ta;
}

// -----------------------------------------
// PUBLIC API
// -----------------------------------------

lv_obj_t* settings_create(void) {
    if (settings_screen != NULL) {
        return settings_screen;
    }
    
    // Initialize styles
    init_styles();
    
    // Load config
    load_config_from_storage();
    
    // Create screen
    settings_screen = lv_obj_create(NULL);
    lv_obj_add_style(settings_screen, &style_screen, 0);
    lv_obj_clear_flag(settings_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // Main container (centered panel)
    lv_obj_t* panel = lv_obj_create(settings_screen);
    lv_obj_set_size(panel, 500, LV_SIZE_CONTENT);
    lv_obj_center(panel);
    lv_obj_add_style(panel, &style_panel, 0);
    
    // Title
    lv_obj_t* title = lv_label_create(panel);
    lv_label_set_text(title, LV_SYMBOL_SETTINGS " CONNECTION SETUP");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(COLOR_TEXT_HI), 0);
    lv_obj_set_style_pad_bottom(title, 20, 0);
    
    // IP Address section
    lv_obj_t* ip_label = create_label(panel, "PC IP ADDRESS");
    lv_obj_set_style_pad_top(ip_label, 10, 0);
    lv_obj_set_style_pad_bottom(ip_label, 4, 0);
    
    ip_input = create_input(panel, "192.168.1.X", current_config.ip);
    
    // Port section
    lv_obj_t* port_label = create_label(panel, "BRIDGE PORT");
    lv_obj_set_style_pad_top(port_label, 16, 0);
    lv_obj_set_style_pad_bottom(port_label, 4, 0);
    
    port_input = create_input(panel, "5000", current_config.port);
    
    // Connect button
    connect_btn = lv_btn_create(panel);
    lv_obj_set_width(connect_btn, LV_PCT(100));
    lv_obj_set_height(connect_btn, 60);
    lv_obj_set_style_pad_top(connect_btn, 24, 0);
    lv_obj_add_style(connect_btn, &style_btn, 0);
    
    lv_obj_t* btn_label = lv_label_create(connect_btn);
    lv_label_set_text(btn_label, "CONNECT");
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_18, 0);
    lv_obj_center(btn_label);
    
    lv_obj_add_event_cb(connect_btn, connect_btn_cb, LV_EVENT_CLICKED, NULL);
    
    // Info text
    lv_obj_t* info = lv_label_create(panel);
    lv_label_set_text(info, "Requires Python Bridge running on host PC.\n"
                           "Ensure CrowPanel is on the same WiFi network.");
    lv_obj_set_style_text_color(info, lv_color_hex(0x64748b), 0);
    lv_obj_set_style_text_font(info, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(info, 20, 0);
    lv_obj_set_width(info, LV_PCT(100));
    
    // Create keyboard (hidden initially)
    keyboard = lv_keyboard_create(settings_screen);
    lv_obj_set_size(keyboard, LV_PCT(100), LV_PCT(50));
    lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(keyboard, keyboard_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    Serial.println("[SETTINGS] Settings page created");
    
    return settings_screen;
}

void settings_load(void) {
    if (settings_screen == NULL) {
        settings_create();
    }
    lv_scr_load(settings_screen);
}

void settings_delete(void) {
    if (settings_screen) {
        lv_obj_del(settings_screen);
        settings_screen = NULL;
        ip_input = NULL;
        port_input = NULL;
        connect_btn = NULL;
        status_label = NULL;
        keyboard = NULL;
        active_textarea = NULL;
    }
}

void settings_hide(void) {
    if (settings_screen) {
        Serial.println("[SETTINGS] Hiding settings page");
        lv_obj_add_flag(settings_screen, LV_OBJ_FLAG_HIDDEN);
    }
}

void settings_show(void) {
    if (settings_screen) {
        Serial.println("[SETTINGS] Showing settings page");
        lv_obj_clear_flag(settings_screen, LV_OBJ_FLAG_HIDDEN);
    }
}

void settings_set_connect_callback(connect_callback_t callback) {
    connect_callback = callback;
}

void settings_get_config(connection_config_t* config) {
    if (config) {
        memcpy(config, &current_config, sizeof(connection_config_t));
    }
}
