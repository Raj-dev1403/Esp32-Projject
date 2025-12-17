/**
 * @file ui.cpp
 * @brief Main UI Manager Implementation
 * @version 2.0
 * @date 2024
 * 
 * Central UI control system that manages page navigation and state
 */

#include "ui.h"
#include "home_page.h"
#include "settings.h"
#include "a320/a320.h"
#include <Arduino.h>

// -----------------------------------------
// PRIVATE VARIABLES
// -----------------------------------------

static aircraft_id_t current_aircraft = AIRCRAFT_A320;
static bool is_connected = true;

// -----------------------------------------
// INTERNAL NAVIGATION CALLBACKS
// -----------------------------------------

/**
 * @brief Internal handler for panel navigation from home page
 */
static void internal_nav_handler(panel_id_t panel_id) {
    Serial.println("========================================");
    Serial.printf("[UI NAV] Navigation requested to panel: %d\n", panel_id);
    
    switch (panel_id) {
        case PANEL_HOME:
            Serial.println("[UI NAV] -> Going to HOME");
            home_page_load();
            break;
            
        case PANEL_SETTINGS:
            Serial.println("[UI NAV] -> Going to SETTINGS");
            settings_load();
            break;
            
        case PANEL_OVERHEAD:
            Serial.println("[UI NAV] -> Loading OVERHEAD panel");
            a320_load_panel(PANEL_OVERHEAD, lv_scr_act());
            break;
            
        case PANEL_AUTOPILOT:
            Serial.println("[UI NAV] -> Loading AUTOPILOT panel");
            a320_load_panel(PANEL_AUTOPILOT, lv_scr_act());
            break;
            
        case PANEL_ECAM:
            Serial.println("[UI NAV] -> ECAM panel (not implemented)");
            a320_load_panel(PANEL_ECAM, lv_scr_act());
            break;
            
        case PANEL_RADIO:
            Serial.println("[UI NAV] -> RADIO panel (not implemented)");
            a320_load_panel(PANEL_RADIO, lv_scr_act());
            break;
            
        case PANEL_MCDU:
            Serial.println("[UI NAV] -> MCDU panel (not implemented)");
            a320_load_panel(PANEL_MCDU, lv_scr_act());
            break;
            
        case PANEL_PEDESTAL:
            Serial.println("[UI NAV] -> PEDESTAL panel (not implemented)");
            a320_load_panel(PANEL_PEDESTAL, lv_scr_act());
            break;
            
        case PANEL_EFIS:
            Serial.println("[UI NAV] -> EFIS panel (not implemented)");
            a320_load_panel(PANEL_EFIS, lv_scr_act());
            break;
            
        case PANEL_CAMERAS:
            Serial.println("[UI NAV] -> CAMERAS panel (not implemented)");
            a320_load_panel(PANEL_CAMERAS, lv_scr_act());
            break;
            
        case PANEL_SYSTEMS:
            Serial.println("[UI NAV] -> SYSTEMS panel (not implemented)");
            a320_load_panel(PANEL_SYSTEMS, lv_scr_act());
            break;
            
        default:
            Serial.printf("[UI NAV] ✗ Unknown panel ID: %d\n", panel_id);
            break;
    }
    
    Serial.println("========================================");
}

/**
 * @brief Internal handler for aircraft selection changes
 */
static void internal_aircraft_handler(aircraft_id_t aircraft) {
    Serial.printf("[UI] Aircraft changed to: %d\n", aircraft);
    current_aircraft = aircraft;
    
    // Update all pages that need to know about aircraft change
    home_page_update_aircraft_display(aircraft);
}

/**
 * @brief Internal handler for settings connect button
 */
static void internal_settings_connect_handler(const connection_config_t* config) {
    Serial.printf("[UI] Settings connect - IP: %s, Port: %s\n",
                  config->ip, config->port);
    // TODO: Implement actual connection logic here
}

// -----------------------------------------
// PUBLIC API IMPLEMENTATION
// -----------------------------------------

void ui_init(void) {
    Serial.println("[UI] Initializing UI system...");
    
    // Create home page
    home_page_create();
    
    // Set up navigation callbacks
    home_page_set_nav_callback(internal_nav_handler);
    home_page_set_aircraft_callback(internal_aircraft_handler);
    
    // Create settings page and set callback
    settings_create();
    settings_set_connect_callback(internal_settings_connect_handler);
    
    // Initialize A320 systems
    a320_init();
    
    // Show home page
    home_page_load();
    
    Serial.println("[UI] ✓ UI system initialized successfully");
}

void ui_on_aircraft_changed(aircraft_id_t aircraft) {
    internal_aircraft_handler(aircraft);
}

void ui_update_connection_status(bool connected) {
    is_connected = connected;
    
    // Update status on all relevant pages
    home_page_update_connection_status(connected);
    
    Serial.printf("[UI] Connection status updated: %s\n",
                  connected ? "CONNECTED" : "DISCONNECTED");
}

void ui_cleanup(void) {
    Serial.println("[UI] Cleaning up UI resources...");
    
    home_page_delete();
    settings_delete();
    
    // Clean up aircraft systems
    a320_cleanup();
    
    Serial.println("[UI] ✓ UI cleanup complete");
}
