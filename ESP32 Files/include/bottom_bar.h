/**
 * @file bottom_bar.h
 * @brief Bottom Navigation Bar Component
 * @version 1.0
 * @date 2024
 */

#ifndef BOTTOM_BAR_H
#define BOTTOM_BAR_H

#include <lvgl.h>
#include "ui_components.h"  // For aircraft_id_t
#include "home_page.h"      // For panel_id_t

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Bottom bar configuration
 */
typedef struct {
    const char* panel_name;              // Current panel name
    const char* aircraft;                // Aircraft name (e.g., "A320")
    bool show_connection;                // Show connection status
    bool connected;                      // Connection state
    panel_id_t current_panel;            // Current panel ID
    aircraft_id_t current_aircraft;      // Current aircraft type
} bottom_bar_config_t;

/**
 * @brief Create bottom navigation bar
 * @param config Configuration for the bottom bar
 * @return Pointer to created bottom bar container
 */
lv_obj_t* bottom_bar_create(const bottom_bar_config_t* config);

/**
 * @brief Update connection status display
 * @param bar Bottom bar object
 * @param connected true if connected, false if disconnected
 */
void bottom_bar_update_connection(lv_obj_t* bar, bool connected);

/**
 * @brief Update panel name display
 * @param bar Bottom bar object
 * @param panel_name Name of current panel
 */
void bottom_bar_update_panel(lv_obj_t* bar, const char* panel_name);

/**
 * @brief Update aircraft display
 * @param bar Bottom bar object
 * @param aircraft Aircraft type
 */
void bottom_bar_update_aircraft(lv_obj_t* bar, aircraft_id_t aircraft);

#ifdef __cplusplus
}
#endif

#endif // BOTTOM_BAR_H
