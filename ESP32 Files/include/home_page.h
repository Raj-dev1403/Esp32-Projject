/**
 * @file home_page.h
 * @brief Home Screen Interface for Aircraft Cockpit Display
 * @version 1.0
 * @date 2024
 */

#ifndef HOME_PAGE_H
#define HOME_PAGE_H

#include <lvgl.h>
#include "ui_components.h"  // Contains aircraft_id_t enum

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Panel identifiers for navigation
 */
typedef enum {
    PANEL_HOME = 0,
    PANEL_OVERHEAD,
    PANEL_AUTOPILOT,
    PANEL_ECAM,
    PANEL_RADIO,
    PANEL_MCDU,
    PANEL_PEDESTAL,
    PANEL_EFIS,
    PANEL_CAMERAS,
    PANEL_SYSTEMS,
    PANEL_SETTINGS
} panel_id_t;

/**
 * @brief Navigation callback type
 * @param panel_id The panel to navigate to
 */
typedef void (*nav_callback_t)(panel_id_t panel_id);

/**
 * @brief Aircraft selection callback type
 * @param aircraft The selected aircraft
 */
typedef void (*aircraft_callback_t)(aircraft_id_t aircraft);

/**
 * @brief Create the home page
 * @return Pointer to the created screen object
 */
lv_obj_t* home_page_create(void);

/**
 * @brief Load (show) the home page
 */
void home_page_load(void);

/**
 * @brief Delete the home page and free resources
 */
void home_page_delete(void);

/**
 * @brief Hide home page (make invisible but keep in memory)
 */
void home_page_hide(void);

/**
 * @brief Show home page (make visible)
 */
void home_page_show(void);

/**
 * @brief Set the navigation callback
 * @param callback Function to call when navigation occurs
 */
void home_page_set_nav_callback(nav_callback_t callback);

/**
 * @brief Set the aircraft selection callback
 * @param callback Function to call when aircraft is selected
 */
void home_page_set_aircraft_callback(aircraft_callback_t callback);

/**
 * @brief Get currently selected aircraft
 * @return Currently selected aircraft type
 */
aircraft_id_t home_page_get_selected_aircraft(void);

/**
 * @brief Update connection status display
 * @param connected true if connected, false if disconnected
 */
void home_page_update_connection_status(bool connected);

/**
 * @brief Update aircraft display label
 * @param aircraft Aircraft to display
 */
void home_page_update_aircraft_display(aircraft_id_t aircraft);

#ifdef __cplusplus
}
#endif

#endif // HOME_PAGE_H
