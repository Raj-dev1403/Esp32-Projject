/**
 * @file settings.h
 * @brief Settings Page Interface
 * @version 1.0
 * @date 2024
 */

#ifndef SETTINGS_H
#define SETTINGS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Connection configuration structure
 */
typedef struct {
    char ip[16];
    char port[6];
} connection_config_t;

/**
 * @brief Connection callback type
 */
typedef void (*connect_callback_t)(const connection_config_t* config);

/**
 * @brief Create settings page
 * @return Pointer to created screen
 */
lv_obj_t* settings_create(void);

/**
 * @brief Load (show) settings page
 */
void settings_load(void);

/**
 * @brief Delete settings page
 */
void settings_delete(void);

/**
 * @brief Hide settings page
 */
void settings_hide(void);

/**
 * @brief Show settings page
 */
void settings_show(void);

/**
 * @brief Set connect button callback
 * @param callback Function to call when connect is pressed
 */
void settings_set_connect_callback(connect_callback_t callback);

/**
 * @brief Get current configuration
 * @param config Pointer to config structure to fill
 */
void settings_get_config(connection_config_t* config);

#ifdef __cplusplus
}
#endif

#endif // SETTINGS_H
