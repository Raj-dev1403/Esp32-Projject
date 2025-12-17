/**
 * @file ui_components.h
 * @brief Reusable UI Components Library for Aircraft Cockpit
 * @version 1.0
 * @date 2024
 * 
 * Provides aircraft-style knobs, switches, toggles, and indicators
 * that can be used across all panels
 */

#ifndef UI_COMPONENTS_H
#define UI_COMPONENTS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// ==================== COMPONENT TYPES ====================

/**
 * @brief FCU Knob Component (like in A320 FCU)
 * Features: Rotary encoder, PUSH/PULL actions, optional selector
 */
typedef struct {
    lv_obj_t* container;      // Main container
    lv_obj_t* value_label;    // Current value display (optional)
    lv_obj_t* knob_body;      // Knob visual
    int32_t value;            // Current value
    int32_t min;              // Minimum value
    int32_t max;              // Maximum value
    int32_t step;             // Step increment
    void (*onChange)(int32_t value);  // Value change callback
    void (*onPush)(void);     // Push callback
    void (*onPull)(void);     // Pull callback
} fcu_knob_t;

/**
 * @brief Pointer Knob Component (Rotary selector)
 * Features: Multiple labeled positions with pointer indicator
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* pointer;
    const char** options;     // Array of option labels
    uint8_t option_count;
    uint8_t current_index;
    void (*onChange)(uint8_t index);
} pointer_knob_t;

/**
 * @brief ECAM Knob Component (Brightness/Volume control)
 * Features: Continuous rotation 0-100%
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* arc;            // Visual arc indicator
    uint8_t value;            // 0-100
    void (*onChange)(uint8_t value);
} ecam_knob_t;

/**
 * @brief Silver Toggle Switch Component
 * Features: 2 or 3 position toggle switch
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* switch_body;
    uint8_t position;         // 0, 1, (2 for 3-position)
    uint8_t max_position;
    void (*onChange)(uint8_t position);
} silver_toggle_t;

/**
 * @brief Gear Indicator Component
 * Features: LED-style indicator (green/red/amber)
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* led;
    lv_color_t color;
    bool is_on;
} gear_indicator_t;

// ==================== FCU KNOB FUNCTIONS ====================

/**
 * @brief Create FCU Knob (A320 Flight Control Unit style)
 * @param parent Parent object
 * @param label Optional label above knob
 * @param label2 Optional second label
 * @param min Minimum value
 * @param max Maximum value
 * @param step Step increment
 * @param initial_value Starting value
 * @param has_selector Show selector notch at top
 * @return Pointer to fcu_knob_t structure
 */
fcu_knob_t* ui_create_fcu_knob(lv_obj_t* parent, 
                                const char* label, 
                                const char* label2,
                                int32_t min, 
                                int32_t max, 
                                int32_t step,
                                int32_t initial_value,
                                bool has_selector);

/**
 * @brief Set FCU knob value
 */
void ui_fcu_knob_set_value(fcu_knob_t* knob, int32_t value);

/**
 * @brief Get FCU knob value
 */
int32_t ui_fcu_knob_get_value(fcu_knob_t* knob);

/**
 * @brief Set change callback
 */
void ui_fcu_knob_set_callback(fcu_knob_t* knob, 
                               void (*onChange)(int32_t),
                               void (*onPush)(void),
                               void (*onPull)(void));

/**
 * @brief Delete FCU knob
 */
void ui_fcu_knob_delete(fcu_knob_t* knob);

// ==================== POINTER KNOB FUNCTIONS ====================

/**
 * @brief Create Pointer Knob (Rotary selector)
 * @param parent Parent object
 * @param label Label above knob
 * @param options Array of option strings
 * @param option_count Number of options
 * @param initial_index Starting index
 * @return Pointer to pointer_knob_t structure
 */
pointer_knob_t* ui_create_pointer_knob(lv_obj_t* parent,
                                        const char* label,
                                        const char** options,
                                        uint8_t option_count,
                                        uint8_t initial_index);

/**
 * @brief Set pointer knob position
 */
void ui_pointer_knob_set_index(pointer_knob_t* knob, uint8_t index);

/**
 * @brief Get pointer knob position
 */
uint8_t ui_pointer_knob_get_index(pointer_knob_t* knob);

/**
 * @brief Set change callback
 */
void ui_pointer_knob_set_callback(pointer_knob_t* knob, void (*onChange)(uint8_t));

/**
 * @brief Delete pointer knob
 */
void ui_pointer_knob_delete(pointer_knob_t* knob);

// ==================== ECAM KNOB FUNCTIONS ====================

/**
 * @brief Create ECAM Knob (Brightness/Volume 0-100%)
 * @param parent Parent object
 * @param label Label above knob
 * @param sub_label Optional sub-label
 * @param initial_value Starting value (0-100)
 * @return Pointer to ecam_knob_t structure
 */
ecam_knob_t* ui_create_ecam_knob(lv_obj_t* parent,
                                  const char* label,
                                  const char* sub_label,
                                  uint8_t initial_value);

/**
 * @brief Set ECAM knob value (0-100)
 */
void ui_ecam_knob_set_value(ecam_knob_t* knob, uint8_t value);

/**
 * @brief Get ECAM knob value
 */
uint8_t ui_ecam_knob_get_value(ecam_knob_t* knob);

/**
 * @brief Set change callback
 */
void ui_ecam_knob_set_callback(ecam_knob_t* knob, void (*onChange)(uint8_t));

/**
 * @brief Delete ECAM knob
 */
void ui_ecam_knob_delete(ecam_knob_t* knob);

// ==================== SILVER TOGGLE FUNCTIONS ====================

/**
 * @brief Create Silver Toggle Switch
 * @param parent Parent object
 * @param label Label above switch
 * @param positions Number of positions (2 or 3)
 * @param initial_pos Starting position
 * @return Pointer to silver_toggle_t structure
 */
silver_toggle_t* ui_create_silver_toggle(lv_obj_t* parent,
                                          const char* label,
                                          uint8_t positions,
                                          uint8_t initial_pos);

/**
 * @brief Set toggle position
 */
void ui_silver_toggle_set_position(silver_toggle_t* toggle, uint8_t position);

/**
 * @brief Get toggle position
 */
uint8_t ui_silver_toggle_get_position(silver_toggle_t* toggle);

/**
 * @brief Set change callback
 */
void ui_silver_toggle_set_callback(silver_toggle_t* toggle, void (*onChange)(uint8_t));

/**
 * @brief Delete silver toggle
 */
void ui_silver_toggle_delete(silver_toggle_t* toggle);

// ==================== GEAR INDICATOR FUNCTIONS ====================

/**
 * @brief Create Gear Indicator (LED style)
 * @param parent Parent object
 * @param label Label below indicator
 * @param color LED color (green/red/amber)
 * @param initial_state Initial on/off state
 * @return Pointer to gear_indicator_t structure
 */
gear_indicator_t* ui_create_gear_indicator(lv_obj_t* parent,
                                            const char* label,
                                            lv_color_t color,
                                            bool initial_state);

/**
 * @brief Set indicator state (on/off)
 */
void ui_gear_indicator_set_state(gear_indicator_t* indicator, bool is_on);

/**
 * @brief Get indicator state
 */
bool ui_gear_indicator_get_state(gear_indicator_t* indicator);

/**
 * @brief Delete gear indicator
 */
void ui_gear_indicator_delete(gear_indicator_t* indicator);

// ==================== BOTTOM BAR COMPONENT ====================

/**
 * @brief Bottom navigation bar with status and navigation buttons
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* status_label;        // Connection status
    lv_obj_t* aircraft_label;      // Current aircraft
    lv_obj_t* panel_label;         // Current panel
    lv_obj_t* btn_home;
    lv_obj_t* btn_settings;
    void (*onHome)(void);
    void (*onSettings)(void);
} bottom_bar_t;

/**
 * @brief Create bottom navigation bar
 * @param parent Parent object (usually screen)
 * @return Pointer to bottom_bar_t structure
 */
bottom_bar_t* ui_create_bottom_bar(lv_obj_t* parent);

/**
 * @brief Update current panel display
 */
void ui_bottom_bar_set_panel(bottom_bar_t* bar, const char* panel_name);

/**
 * @brief Update current aircraft display
 */
void ui_bottom_bar_set_aircraft(bottom_bar_t* bar, const char* aircraft_name);

/**
 * @brief Update connection status
 */
void ui_bottom_bar_set_connection(bottom_bar_t* bar, bool connected);

/**
 * @brief Set navigation callbacks
 */
void ui_bottom_bar_set_callbacks(bottom_bar_t* bar, 
                                  void (*onHome)(void),
                                  void (*onSettings)(void));

/**
 * @brief Delete bottom bar
 */
void ui_bottom_bar_delete(bottom_bar_t* bar);

// ==================== AIRCRAFT SELECTOR COMPONENT ====================

/**
 * @brief Aircraft types supported
 */
typedef enum {
    AIRCRAFT_A320 = 0,
    AIRCRAFT_A330,
    AIRCRAFT_A340,
    AIRCRAFT_A350,
    AIRCRAFT_A380,
    AIRCRAFT_B737,
    AIRCRAFT_B777,
    AIRCRAFT_ATR72,
    AIRCRAFT_COUNT_ALL
} aircraft_id_t;

/**
 * @brief Aircraft selector component (horizontal scrolling cards)
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* card_buttons[AIRCRAFT_COUNT_ALL];
    aircraft_id_t selected_aircraft;
    void (*onAircraftChange)(aircraft_id_t aircraft);
} aircraft_selector_t;

/**
 * @brief Create aircraft selector component
 * @param parent Parent object
 * @param initial_aircraft Initially selected aircraft
 * @return Pointer to aircraft_selector_t structure
 */
aircraft_selector_t* ui_create_aircraft_selector(lv_obj_t* parent, 
                                                  aircraft_id_t initial_aircraft);

/**
 * @brief Set selected aircraft
 */
void ui_aircraft_selector_set_aircraft(aircraft_selector_t* selector, 
                                        aircraft_id_t aircraft);

/**
 * @brief Get selected aircraft
 */
aircraft_id_t ui_aircraft_selector_get_aircraft(aircraft_selector_t* selector);

/**
 * @brief Set aircraft change callback
 */
void ui_aircraft_selector_set_callback(aircraft_selector_t* selector,
                                        void (*onAircraftChange)(aircraft_id_t));

/**
 * @brief Delete aircraft selector
 */
void ui_aircraft_selector_delete(aircraft_selector_t* selector);

/**
 * @brief Get aircraft name string
 */
const char* ui_get_aircraft_name(aircraft_id_t aircraft);


// ==================== HELPER COLORS ====================

#define UI_COLOR_AMBER      0xff9500
#define UI_COLOR_GREEN      0x00ff00
#define UI_COLOR_RED        0xff0000
#define UI_COLOR_CYAN       0x06b6d4
#define UI_COLOR_WHITE      0xffffff
#define UI_COLOR_KNOB_BASE  0x2d3748
#define UI_COLOR_KNOB_BODY  0xcbd5e1

#ifdef __cplusplus
}
#endif

#endif // UI_COMPONENTS_H
