/**
 * @file a320.h
 * @brief A320 Aircraft System Manager
 * @version 1.0
 * @date 2024
 */

#ifndef A320_H
#define A320_H

#include <lvgl.h>
#include "home_page.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize A320 system
 */
void a320_init(void);

/**
 * @brief Load specific A320 panel
 * @param panel_id Panel to display (from panel_id_t enum)
 * @param parent Parent container (use lv_scr_act() for fullscreen)
 */
void a320_load_panel(panel_id_t panel_id, lv_obj_t* parent);

/**
 * @brief Clean up A320 resources
 */
void a320_cleanup(void);

#ifdef __cplusplus
}
#endif

#endif // A320_H
