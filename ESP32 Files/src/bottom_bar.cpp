/**
 * @file bottom_bar.cpp
 * @brief Bottom Navigation Bar Implementation
 * @version 1.0
 * @date 2024
 */

#include "bottom_bar.h"
#include <Arduino.h>

// Color definitions
#define COLOR_BG        0x1a1a1a
#define COLOR_TEXT      0xd1d5db
#define COLOR_ACCENT    0xff9500
#define COLOR_GREEN     0x00ff00
#define COLOR_RED       0xff0000
#define COLOR_BORDER    0x333333

// Aircraft names array
static const char* aircraft_names[] = {
    "A320", "A330", "A340", "A350", "A380", "B737", "B777",
    "GENERIC", "GENERIC", "GENERIC"  // Padding for safety
};

// Bottom bar components
typedef struct {
    lv_obj_t* container;
    lv_obj_t* panel_label;
    lv_obj_t* connection_label;
    lv_obj_t* aircraft_label;
} bottom_bar_components_t;

/**
 * @brief Navigation callback for HOME button
 */
static void home_btn_cb(lv_event_t* e) {
    Serial.println("[BOTTOM_BAR] HOME button pressed");
    // This will be handled by the main navigation system
}

/**
 * @brief Navigation callback for SETTINGS button
 */
static void settings_btn_cb(lv_event_t* e) {
    Serial.println("[BOTTOM_BAR] SETTINGS button pressed");
    // This will be handled by the main navigation system
}

lv_obj_t* bottom_bar_create(const bottom_bar_config_t* config) {
    // Main container (800x60px at bottom)
    lv_obj_t* bar = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bar, 800, 60);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_border_color(bar, lv_color_hex(COLOR_BORDER), 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 10, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    
    // Flex layout
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // LEFT SECTION: Panel info
    lv_obj_t* left_cont = lv_obj_create(bar);
    lv_obj_set_size(left_cont, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(left_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(left_cont, 0, 0);
    lv_obj_set_style_pad_all(left_cont, 0, 0);
    lv_obj_set_flex_flow(left_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(left_cont, 15, 0);
    
    // Panel label
    lv_obj_t* panel_label = lv_label_create(left_cont);
    lv_label_set_text_fmt(panel_label, "PANEL: %s", config->panel_name ? config->panel_name : "HOME");
    lv_obj_set_style_text_color(panel_label, lv_color_hex(COLOR_ACCENT), 0);
    lv_obj_set_style_text_font(panel_label, &lv_font_montserrat_14, 0);
    
    // Aircraft label
    const char* aircraft_name = "A320";
    if (config->current_aircraft >= 0 && config->current_aircraft < AIRCRAFT_COUNT_ALL) {
        aircraft_name = aircraft_names[config->current_aircraft];
    }
    
    lv_obj_t* aircraft_label = lv_label_create(left_cont);
    lv_label_set_text_fmt(aircraft_label, "ACFT: %s", aircraft_name);
    lv_obj_set_style_text_color(aircraft_label, lv_color_hex(COLOR_TEXT), 0);
    lv_obj_set_style_text_font(aircraft_label, &lv_font_montserrat_14, 0);
    
    // Connection label (if enabled)
    lv_obj_t* connection_label = NULL;
    if (config->show_connection) {
        connection_label = lv_label_create(left_cont);
        if (config->connected) {
            lv_label_set_text_fmt(connection_label, "%s CONNECTED", LV_SYMBOL_OK);
            lv_obj_set_style_text_color(connection_label, lv_color_hex(COLOR_GREEN), 0);
        } else {
            lv_label_set_text_fmt(connection_label, "%s DISCONNECTED", LV_SYMBOL_CLOSE);
            lv_obj_set_style_text_color(connection_label, lv_color_hex(COLOR_RED), 0);
        }
        lv_obj_set_style_text_font(connection_label, &lv_font_montserrat_14, 0);
    }
    
    // RIGHT SECTION: Action buttons
    lv_obj_t* right_cont = lv_obj_create(bar);
    lv_obj_set_size(right_cont, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(right_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(right_cont, 0, 0);
    lv_obj_set_style_pad_all(right_cont, 0, 0);
    lv_obj_set_flex_flow(right_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(right_cont, 10, 0);
    
    // SETTINGS button
    lv_obj_t* btn_settings = lv_btn_create(right_cont);
    lv_obj_set_size(btn_settings, 100, 40);
    lv_obj_set_style_bg_color(btn_settings, lv_color_hex(0x2a2a2a), 0);
    lv_obj_set_style_border_color(btn_settings, lv_color_hex(COLOR_BORDER), 0);
    lv_obj_set_style_border_width(btn_settings, 1, 0);
    lv_obj_set_style_radius(btn_settings, 6, 0);
    
    lv_obj_t* lbl_settings = lv_label_create(btn_settings);
    lv_label_set_text(lbl_settings, "SETTINGS");
    lv_obj_center(lbl_settings);
    lv_obj_set_style_text_color(lbl_settings, lv_color_hex(COLOR_TEXT), 0);
    lv_obj_set_style_text_font(lbl_settings, &lv_font_montserrat_12, 0);
    lv_obj_add_event_cb(btn_settings, settings_btn_cb, LV_EVENT_CLICKED, NULL);
    
    // HOME button
    lv_obj_t* btn_home = lv_btn_create(right_cont);
    lv_obj_set_size(btn_home, 100, 40);
    lv_obj_set_style_bg_color(btn_home, lv_color_hex(COLOR_ACCENT), 0);
    lv_obj_set_style_border_width(btn_home, 0, 0);
    lv_obj_set_style_radius(btn_home, 6, 0);
    
    lv_obj_t* lbl_home = lv_label_create(btn_home);
    lv_label_set_text_fmt(lbl_home, "%s HOME", LV_SYMBOL_HOME);
    lv_obj_center(lbl_home);
    lv_obj_set_style_text_color(lbl_home, lv_color_black(), 0);
    lv_obj_set_style_text_font(lbl_home, &lv_font_montserrat_12, 0);
    lv_obj_add_event_cb(btn_home, home_btn_cb, LV_EVENT_CLICKED, NULL);
    
    // Store component references in user data
    bottom_bar_components_t* components = (bottom_bar_components_t*)lv_mem_alloc(sizeof(bottom_bar_components_t));
    if (components) {
        components->container = bar;
        components->panel_label = panel_label;
        components->connection_label = connection_label;
        components->aircraft_label = aircraft_label;
        lv_obj_set_user_data(bar, components);
    }
    
    return bar;
}

void bottom_bar_update_connection(lv_obj_t* bar, bool connected) {
    if (!bar) return;
    
    bottom_bar_components_t* comp = (bottom_bar_components_t*)lv_obj_get_user_data(bar);
    if (comp && comp->connection_label) {
        if (connected) {
            lv_label_set_text_fmt(comp->connection_label, "%s CONNECTED", LV_SYMBOL_OK);
            lv_obj_set_style_text_color(comp->connection_label, lv_color_hex(COLOR_GREEN), 0);
        } else {
            lv_label_set_text_fmt(comp->connection_label, "%s DISCONNECTED", LV_SYMBOL_CLOSE);
            lv_obj_set_style_text_color(comp->connection_label, lv_color_hex(COLOR_RED), 0);
        }
    }
}

void bottom_bar_update_panel(lv_obj_t* bar, const char* panel_name) {
    if (!bar || !panel_name) return;
    
    bottom_bar_components_t* comp = (bottom_bar_components_t*)lv_obj_get_user_data(bar);
    if (comp && comp->panel_label) {
        lv_label_set_text_fmt(comp->panel_label, "PANEL: %s", panel_name);
    }
}

void bottom_bar_update_aircraft(lv_obj_t* bar, aircraft_id_t aircraft) {
    if (!bar) return;
    
    bottom_bar_components_t* comp = (bottom_bar_components_t*)lv_obj_get_user_data(bar);
    if (comp && comp->aircraft_label) {
        if (aircraft >= 0 && aircraft < AIRCRAFT_COUNT_ALL) {
            lv_label_set_text_fmt(comp->aircraft_label, "ACFT: %s", aircraft_names[aircraft]);
        }
    }
}
