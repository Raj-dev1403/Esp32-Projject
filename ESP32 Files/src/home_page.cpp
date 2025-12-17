/**
 * @file home_page.cpp
 * @brief Home Screen Implementation for Aircraft Cockpit Display
 * @version 1.0
 * @date 2024
 * 
 * Optimized for ESP32-S3 CrowPanel Advance 5" 800x480
 * Uses LVGL 8.3.11 with DMA and PSRAM optimization
 */

#include "home_page.h"
#include "ui_components.h"
#include <Arduino.h>

// -----------------------------------------
// CONFIGURATION & DEFINITIONS
// -----------------------------------------

// Display dimensions
#define SCREEN_WIDTH    800
#define SCREEN_HEIGHT   480
#define TOP_BAR_HEIGHT  120
#define GRID_HEIGHT     300
#define BOTTOM_HEIGHT   60

// Color Palette (Airbus cockpit inspired)
#define COLOR_BG         0x0f172a  // Dark slate
#define COLOR_PANEL_BG   0x1a1a1a  // Panel background
#define COLOR_BORDER     0x333333  // Border gray
#define COLOR_TEXT       0x9ca3af  // Light gray text
#define COLOR_TEXT_HI    0xffffff  // White text
#define COLOR_ACCENT     0xff9500  // Amber (Airbus orange)
#define COLOR_CYAN       0x06b6d4  // Cyan
#define COLOR_GREEN      0x00ff00  // Status green

// Aircraft names
static const char* aircraft_names[] = {
    "A320", "A330", "A340", "A350", "A380", "B737", "B777",
    "GENERIC", "GENERIC", "GENERIC"  // Padding to match AIRCRAFT_COUNT_ALL
};

// Panel button configuration
typedef struct {
    const char* name;
    const char* symbol;
    panel_id_t id;
    bool accent;
} panel_btn_config_t;

static const panel_btn_config_t panel_buttons[] = {
    {"OVERHEAD",  LV_SYMBOL_CHARGE,    PANEL_OVERHEAD,   false},
    {"AUTOPILOT", LV_SYMBOL_GPS,       PANEL_AUTOPILOT,  true},
    {"ECAM",      LV_SYMBOL_WARNING,   PANEL_ECAM,       false},
    {"RADIO",     LV_SYMBOL_WIFI,      PANEL_RADIO,      false},
    {"MCDU",      LV_SYMBOL_KEYBOARD,  PANEL_MCDU,       false},
    {"PEDESTAL",  LV_SYMBOL_SETTINGS,  PANEL_PEDESTAL,   false},
    {"EFIS",      LV_SYMBOL_EYE_OPEN,  PANEL_EFIS,       false},
    {"CAMERAS",   LV_SYMBOL_VIDEO,     PANEL_CAMERAS,    false},
    {"SYSTEMS",   LV_SYMBOL_DRIVE,     PANEL_SYSTEMS,    false}
};

// -----------------------------------------
// PRIVATE VARIABLES
// -----------------------------------------

static lv_obj_t* screen = NULL;
static lv_obj_t* aircraft_buttons[AIRCRAFT_COUNT_ALL] = {NULL};
static lv_obj_t* status_label = NULL;
static lv_obj_t* aircraft_label = NULL;
static aircraft_id_t selected_aircraft = AIRCRAFT_A320;
static nav_callback_t nav_callback = NULL;
static aircraft_callback_t aircraft_callback = NULL;

// Styles
static lv_style_t style_base;
static lv_style_t style_btn_default;
static lv_style_t style_btn_checked;
static lv_style_t style_grid_btn;
static lv_style_t style_grid_btn_accent;
static bool styles_initialized = false;

// -----------------------------------------
// STYLE INITIALIZATION
// -----------------------------------------

static void init_styles(void) {
    if (styles_initialized) return;
    
    // Base Screen Style
    lv_style_init(&style_base);
    lv_style_set_bg_color(&style_base, lv_color_hex(COLOR_BG));
    lv_style_set_pad_all(&style_base, 0);
    lv_style_set_border_width(&style_base, 0);
    
    // Default Button (Aircraft selector)
    lv_style_init(&style_btn_default);
    lv_style_set_bg_color(&style_btn_default, lv_color_hex(0x1a1a1a));
    lv_style_set_border_color(&style_btn_default, lv_color_hex(COLOR_BORDER));
    lv_style_set_border_width(&style_btn_default, 1);
    lv_style_set_radius(&style_btn_default, 8);
    lv_style_set_text_color(&style_btn_default, lv_color_hex(COLOR_TEXT));
    lv_style_set_pad_all(&style_btn_default, 8);
    
    // Checked Button (Selected Aircraft)
    lv_style_init(&style_btn_checked);
    lv_style_set_bg_color(&style_btn_checked, lv_color_hex(0x2a2a2a));
    lv_style_set_border_color(&style_btn_checked, lv_color_hex(COLOR_ACCENT));
    lv_style_set_border_width(&style_btn_checked, 2);
    lv_style_set_text_color(&style_btn_checked, lv_color_hex(COLOR_TEXT_HI));
    lv_style_set_shadow_width(&style_btn_checked, 15);
    lv_style_set_shadow_color(&style_btn_checked, lv_color_hex(COLOR_ACCENT));
    lv_style_set_shadow_opa(&style_btn_checked, LV_OPA_30);
    
    // Grid Button (Navigation)
    lv_style_init(&style_grid_btn);
    lv_style_set_bg_color(&style_grid_btn, lv_color_hex(0x262626));
    lv_style_set_border_color(&style_grid_btn, lv_color_hex(0x404040));
    lv_style_set_border_width(&style_grid_btn, 2);
    lv_style_set_radius(&style_grid_btn, 12);
    lv_style_set_shadow_width(&style_grid_btn, 10);
    lv_style_set_shadow_color(&style_grid_btn, lv_color_black());
    lv_style_set_shadow_opa(&style_grid_btn, LV_OPA_50);
    lv_style_set_text_color(&style_grid_btn, lv_color_hex(COLOR_TEXT));
    
    // Grid Button Accent (e.g., Autopilot)
    lv_style_init(&style_grid_btn_accent);
    lv_style_set_bg_color(&style_grid_btn_accent, lv_color_hex(0x332a00));
    lv_style_set_border_color(&style_grid_btn_accent, lv_color_hex(COLOR_ACCENT));
    lv_style_set_text_color(&style_grid_btn_accent, lv_color_hex(COLOR_ACCENT));
    
    styles_initialized = true;
}

// -----------------------------------------
// EVENT CALLBACKS
// -----------------------------------------

static void aircraft_select_cb(lv_event_t* e) {
    lv_obj_t* btn = lv_event_get_target(e);
    aircraft_id_t aircraft = (aircraft_id_t)(intptr_t)lv_event_get_user_data(e);
    
    // Clear all other buttons
    int aircraft_count = (AIRCRAFT_COUNT_ALL > 7) ? 7 : AIRCRAFT_COUNT_ALL;
    for (int i = 0; i < AIRCRAFT_COUNT_ALL; i++) {
        if (aircraft_buttons[i]) {
            lv_obj_clear_state(aircraft_buttons[i], LV_STATE_CHECKED);
        }
    }
    
    // Set checked state
    lv_obj_add_state(btn, LV_STATE_CHECKED);
    selected_aircraft = aircraft;
    
    // Update status bar
    home_page_update_aircraft_display(aircraft);
    
    // Call callback if set
    if (aircraft_callback) {
        aircraft_callback(aircraft);
    }
    
    Serial.printf("[HOME] Aircraft selected: %s\n", aircraft_names[aircraft]);
}

static void nav_button_cb(lv_event_t* e) {
    panel_id_t panel = (panel_id_t)(intptr_t)lv_event_get_user_data(e);
    Serial.printf("[HOME] Navigate to panel: %d\n", panel);
    
    if (nav_callback) {
        nav_callback(panel);
    }
}

// -----------------------------------------
// UI CREATION FUNCTIONS
// -----------------------------------------

/**
 * Create top bar with aircraft selector
 * Height: 120px, Width: 800px
 */
static void create_top_bar(lv_obj_t* parent) {
    lv_obj_t* cont = lv_obj_create(parent);
    lv_obj_set_size(cont, SCREEN_WIDTH, TOP_BAR_HEIGHT);
    lv_obj_align(cont, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(cont, lv_color_hex(COLOR_PANEL_BG), 0);
    lv_obj_set_style_border_side(cont, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(cont, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_border_opa(cont, LV_OPA_10, 0);
    lv_obj_set_style_border_width(cont, 1, 0);
    lv_obj_set_style_pad_all(cont, 8, 0);
    lv_obj_set_style_radius(cont, 0, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);
    
    // Flex layout for buttons
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(cont, 6, 0);
    
    // Create aircraft selector buttons
    for (int i = 0; i < AIRCRAFT_COUNT_ALL; i++) {
        lv_obj_t* btn = lv_btn_create(cont);
        aircraft_buttons[i] = btn;
        lv_obj_set_size(btn, 105, 100);
        lv_obj_add_style(btn, &style_btn_default, 0);
        lv_obj_add_style(btn, &style_btn_checked, LV_STATE_CHECKED);
        
        // Layout: Icon above Label
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        
        // Icon (placeholder)
        lv_obj_t* icon = lv_label_create(btn);
        lv_label_set_text(icon, LV_SYMBOL_UP); // Aircraft symbol
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_28, 0);
        
        // Label
        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, aircraft_names[i]);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_pad_top(lbl, 8, 0);
        
        // Event handler
        lv_obj_add_event_cb(btn, aircraft_select_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        
        // Select first by default
        if (i == 0) {
            lv_obj_add_state(btn, LV_STATE_CHECKED);
        }
    }
}

/**
 * Create main navigation grid (3x3)
 * Height: 300px, Width: 800px
 */
static void create_main_grid(lv_obj_t* parent) {
    lv_obj_t* cont = lv_obj_create(parent);
    lv_obj_set_size(cont, SCREEN_WIDTH, GRID_HEIGHT);
    lv_obj_align(cont, LV_ALIGN_TOP_MID, 0, TOP_BAR_HEIGHT);
    lv_obj_set_style_bg_color(cont, lv_color_hex(COLOR_PANEL_BG), 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_style_pad_all(cont, 16, 0);
    lv_obj_set_style_radius(cont, 0, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);
    
    // Grid layout: 3 columns x 3 rows
    static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
    lv_obj_set_layout(cont, LV_LAYOUT_GRID);
    lv_obj_set_grid_dsc_array(cont, col_dsc, row_dsc);
    lv_obj_set_style_pad_row(cont, 12, 0);
    lv_obj_set_style_pad_column(cont, 12, 0);
    
    // Create 9 navigation buttons
    for (int i = 0; i < 9; i++) {
        lv_obj_t* btn = lv_btn_create(cont);
        lv_obj_add_style(btn, &style_grid_btn, 0);
        
        // Apply accent style if needed
        if (panel_buttons[i].accent) {
            lv_obj_add_style(btn, &style_grid_btn_accent, 0);
        }
        
        // Grid position
        lv_obj_set_grid_cell(btn, LV_GRID_ALIGN_STRETCH, i % 3, 1,
                              LV_GRID_ALIGN_STRETCH, i / 3, 1);
        
        // Layout: Icon above Label
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        
        // Icon
        lv_obj_t* icon = lv_label_create(btn);
        lv_label_set_text(icon, panel_buttons[i].symbol);
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_28, 0);
        
        // Label
        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, panel_buttons[i].name);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_pad_top(lbl, 8, 0);
        
        // Event handler
        lv_obj_add_event_cb(btn, nav_button_cb, LV_EVENT_CLICKED, (void*)(intptr_t)panel_buttons[i].id);
    }
}

/**
 * Create bottom status bar
 * Height: 60px, Width: 800px
 */
static void create_bottom_bar(lv_obj_t* parent) {
    lv_obj_t* cont = lv_obj_create(parent);
    lv_obj_set_size(cont, SCREEN_WIDTH, BOTTOM_HEIGHT);
    lv_obj_align(cont, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(cont, lv_color_hex(0x0f0f0f), 0);
    lv_obj_set_style_border_side(cont, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_color(cont, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_border_opa(cont, LV_OPA_10, 0);
    lv_obj_set_style_border_width(cont, 1, 0);
    lv_obj_set_style_pad_hor(cont, 16, 0);
    lv_obj_set_style_radius(cont, 0, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // LEFT: Status indicators
    lv_obj_t* left_grp = lv_obj_create(cont);
    lv_obj_set_size(left_grp, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(left_grp, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(left_grp, 0, 0);
    lv_obj_set_style_pad_all(left_grp, 0, 0);
    lv_obj_set_flex_flow(left_grp, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(left_grp, 15, 0);
    
    // Connection status
    status_label = lv_label_create(left_grp);
    lv_label_set_text_fmt(status_label, "%s CONNECTED", LV_SYMBOL_OK);
    lv_obj_set_style_text_color(status_label, lv_color_hex(COLOR_GREEN), 0);
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_14, 0);
    
    // Aircraft display
    aircraft_label = lv_label_create(left_grp);
    lv_label_set_text(aircraft_label, "ACFT: A320");
    lv_obj_set_style_text_color(aircraft_label, lv_color_hex(COLOR_ACCENT), 0);
    lv_obj_set_style_text_font(aircraft_label, &lv_font_montserrat_14, 0);
    
    // RIGHT: Action buttons
    lv_obj_t* right_grp = lv_obj_create(cont);
    lv_obj_set_size(right_grp, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(right_grp, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(right_grp, 0, 0);
    lv_obj_set_style_pad_all(right_grp, 0, 0);
    lv_obj_set_flex_flow(right_grp, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(right_grp, 10, 0);
    
    // Settings button
    lv_obj_t* btn_settings = lv_btn_create(right_grp);
    lv_obj_set_size(btn_settings, LV_SIZE_CONTENT, 40);
    lv_obj_add_style(btn_settings, &style_btn_default, 0);
    lv_obj_t* lbl_settings = lv_label_create(btn_settings);
    lv_label_set_text(lbl_settings, "SETTINGS");
    lv_obj_set_style_text_font(lbl_settings, &lv_font_montserrat_14, 0);
    lv_obj_add_event_cb(btn_settings, nav_button_cb, LV_EVENT_CLICKED, (void*)(intptr_t)PANEL_SETTINGS);
    
    // Home button (accented)
    lv_obj_t* btn_home = lv_btn_create(right_grp);
    lv_obj_set_size(btn_home, LV_SIZE_CONTENT, 40);
    lv_obj_set_style_bg_color(btn_home, lv_color_hex(COLOR_ACCENT), 0);
    lv_obj_set_style_border_color(btn_home, lv_color_hex(COLOR_ACCENT), 0);
    lv_obj_set_style_border_width(btn_home, 2, 0);
    lv_obj_set_style_radius(btn_home, 8, 0);
    lv_obj_t* lbl_home = lv_label_create(btn_home);
    lv_label_set_text_fmt(lbl_home, "%s HOME", LV_SYMBOL_HOME);
    lv_obj_set_style_text_color(lbl_home, lv_color_black(), 0);
    lv_obj_set_style_text_font(lbl_home, &lv_font_montserrat_14, 0);
    lv_obj_add_event_cb(btn_home, nav_button_cb, LV_EVENT_CLICKED, (void*)(intptr_t)PANEL_HOME);
}

// -----------------------------------------
// PUBLIC API IMPLEMENTATION
// -----------------------------------------

lv_obj_t* home_page_create(void) {
    if (screen != NULL) {
        return screen;
    }
    
    // Initialize styles
    init_styles();
    
    // Create main screen
    screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &style_base, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create UI sections
    create_top_bar(screen);
    create_main_grid(screen);
    create_bottom_bar(screen);
    
    Serial.println("[HOME] Home page created successfully");
    
    return screen;
}

void home_page_load(void) {
    if (screen == NULL) {
        home_page_create();
    }
    
    lv_scr_load(screen);
    Serial.println("[HOME] Home page loaded");
}

void home_page_delete(void) {
    if (screen) {
        lv_obj_del(screen);
        screen = NULL;
        
        // Reset pointers
        int max_aircraft = (AIRCRAFT_COUNT_ALL < 7) ? AIRCRAFT_COUNT_ALL : 7;
        for (int i = 0; i < AIRCRAFT_COUNT_ALL; i++) {
            aircraft_buttons[i] = NULL;
        }
        status_label = NULL;
        aircraft_label = NULL;
        
        Serial.println("[HOME] Home page deleted");
    }
}

void home_page_hide(void) {
    // Implementation not needed for screen switching
}

void home_page_show(void) {
    // Implementation not needed for screen switching
}

void home_page_set_nav_callback(nav_callback_t callback) {
    nav_callback = callback;
}

void home_page_set_aircraft_callback(aircraft_callback_t callback) {
    aircraft_callback = callback;
}

aircraft_id_t home_page_get_selected_aircraft(void) {
    return selected_aircraft;
}

void home_page_update_connection_status(bool connected) {
    if (status_label) {
        if (connected) {
            lv_label_set_text_fmt(status_label, "%s CONNECTED", LV_SYMBOL_OK);
            lv_obj_set_style_text_color(status_label, lv_color_hex(COLOR_GREEN), 0);
        } else {
            lv_label_set_text_fmt(status_label, "%s DISCONNECTED", LV_SYMBOL_CLOSE);
            lv_obj_set_style_text_color(status_label, lv_color_hex(0xff0000), 0);
        }
    }
}

void home_page_update_aircraft_display(aircraft_id_t aircraft) {
    if (aircraft_label && aircraft < AIRCRAFT_COUNT_ALL) {
        lv_label_set_text_fmt(aircraft_label, "ACFT: %s", aircraft_names[aircraft]);
    }
}
