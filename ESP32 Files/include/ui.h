/**
 * @file ui.h
 * @brief Main UI Manager Interface
 * @version 2.0
 * @date 2024
 */

#ifndef UI_H
#define UI_H

#include <lvgl.h>
#include "ui_components.h"
#include "home_page.h"
#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the UI system
 * 
 * Creates all pages, sets up callbacks, and shows the home page
 */
void ui_init(void);

/**
 * @brief Handle aircraft selection change
 * @param aircraft Selected aircraft
 */
void ui_on_aircraft_changed(aircraft_id_t aircraft);

/**
 * @brief Update connection status across all pages
 * @param connected true if connected, false if disconnected
 */
void ui_update_connection_status(bool connected);

/**
 * @brief Clean up UI resources
 */
void ui_cleanup(void);

#ifdef __cplusplus
}
#endif

#endif // UI_H
