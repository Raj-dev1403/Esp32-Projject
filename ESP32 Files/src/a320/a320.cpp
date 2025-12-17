/**
 * @file a320.cpp
 * @brief A320 Aircraft System Manager Implementation
 * @version 1.0
 * @date 2024
 */

#include "a320/a320.h"
#include "a320/a320_autopilot.h"
#include "a320/a320_overhead.h"
#include <Arduino.h>

static lv_obj_t* current_panel = nullptr;
static panel_id_t current_panel_id = PANEL_HOME;

void a320_init(void) {
    Serial.println("[A320] Initializing A320 aircraft system...");
    current_panel = nullptr;
    current_panel_id = PANEL_HOME;
    Serial.println("[A320] ✓ Initialization complete");
}

void a320_load_panel(panel_id_t panel_id, lv_obj_t* parent) {
    // Clean up existing panel
    if (current_panel) {
        lv_obj_del(current_panel);
        current_panel = nullptr;
    }
    
    current_panel_id = panel_id;
    
    // Create new panel
    switch (panel_id) {
        case PANEL_AUTOPILOT:
            current_panel = a320_autopilot_create(parent);
            Serial.println("[A320] Loaded AUTOPILOT panel");
            break;
            
        case PANEL_OVERHEAD:
            current_panel = a320_overhead_create(parent);
            Serial.println("[A320] Loaded OVERHEAD panel");
            break;
            
        case PANEL_ECAM:
            Serial.println("[A320] ECAM panel not yet implemented");
            // TODO: Add ECAM panel
            break;
            
        case PANEL_RADIO:
            Serial.println("[A320] RADIO panel not yet implemented");
            // TODO: Add radio panel
            break;
            
        case PANEL_MCDU:
            Serial.println("[A320] MCDU panel not yet implemented");
            // TODO: Add MCDU panel
            break;
            
        case PANEL_PEDESTAL:
            Serial.println("[A320] PEDESTAL panel not yet implemented");
            // TODO: Add pedestal panel
            break;
            
        case PANEL_EFIS:
            Serial.println("[A320] EFIS panel not yet implemented");
            // TODO: Add EFIS panel
            break;
            
        default:
            Serial.printf("[A320] Panel %d not yet implemented\n", panel_id);
            break;
    }
}

void a320_cleanup(void) {
    if (current_panel) {
        lv_obj_del(current_panel);
        current_panel = nullptr;
    }
    current_panel_id = PANEL_HOME;
    Serial.println("[A320] Cleanup complete");
}
