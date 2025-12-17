/**
 * @file a320_overhead.h
 * @brief A320 Overhead Panel with Dark Cockpit Philosophy & Label Mapping
 */

#ifndef A320_OVERHEAD_H
#define A320_OVERHEAD_H

#include <lvgl.h>
#include <Arduino.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Button text colors
 */
typedef enum {
    TEXT_COLOR_OFF = 0,     // Dim/invisible (0x444444)
    TEXT_COLOR_AMBER,       // Fault (0xff9500)
    TEXT_COLOR_GREEN,       // Available (0x00c800)
    TEXT_COLOR_CYAN,        // On (0x00ffff)
    TEXT_COLOR_WHITE        // Off/Manual (0xffffff)
} text_color_t;

/**
 * @brief Button ID enumeration
 */
typedef enum {
    BTN_GPWS = 0,
    BTN_OXYGEN,
    BTN_BAT1,
    BTN_BAT2,
    BTN_EXT_PWR,      // underscore
    BTN_FUEL_L1,      // underscore
    BTN_FUEL_L2,      // underscore
    BTN_FUEL_CTR1,    // underscore
    BTN_FUEL_CTR2,    // underscore
    BTN_FUEL_R1,      // underscore
    BTN_FUEL_R2,      // underscore
    BTN_APU_MST,      // underscore
    BTN_APU_STRT,     // underscore
    BTN_APU_BLEED,    // underscore
    BTN_PACK1,
    BTN_PACK2,
    BTN_WING_ICE,     // underscore
    BTN_ENG1_ICE,     // underscore
    BTN_ENG2_ICE,     // underscore
    BTN_COUNT
} overhead_btn_id_t;

/**
 * @brief Button press callback
 */
typedef void (*overhead_button_callback_t)(overhead_btn_id_t btn_id);

/**
 * @brief Create overhead panel
 */
lv_obj_t* a320_overhead_create(lv_obj_t* parent);

/**
 * @brief Switch pages (1=Systems, 2=Lights)
 */
void a320_overhead_switch_page(uint8_t page_id);

/**
 * @brief Update button state with separate top/bottom colors
 * @param btn_id Button identifier
 * @param top_color Top label color (use TEXT_COLOR_OFF to dim)
 * @param bot_color Bottom label color (use TEXT_COLOR_OFF to dim)
 * 
 * Color mapping based on button type:
 * - Battery: top=FAULT(amber), bottom=OFF(white)
 * - Ext Power: top=AVAIL(green), bottom=ON(white)
 * - Fuel Pump: top=FAULT(amber), bottom=OFF(white)
 * - APU Master: top=FAULT(amber), bottom=ON(cyan)
 * - APU Start: top=AVAIL(green), bottom=ON(cyan)
 * - Pack: top=FAULT(amber), bottom=OFF(white)
 * - Anti-Ice: top=FAULT(amber), bottom=ON(cyan)
 * - Oxygen: bottom=ON(white)
 * - GPWS: top=FAULT(amber), bottom=OFF(white)
 */
void a320_overhead_update_button(overhead_btn_id_t btn_id,
                                   text_color_t top_color,
                                   text_color_t bot_color);

/**
 * @brief Set button press callback
 */
void a320_overhead_set_button_callback(overhead_button_callback_t callback);

/**
 * @brief Cleanup
 */
void a320_overhead_cleanup(void);

#ifdef __cplusplus
}
#endif

#endif // A320_OVERHEAD_H
