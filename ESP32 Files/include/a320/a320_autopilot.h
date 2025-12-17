#pragma once
#include <lvgl.h>

// FCU (Flight Control Unit) Autopilot Panel
lv_obj_t* a320_autopilot_create(lv_obj_t *parent);

// FCU State Structure
struct FCUState {
    int16_t spd;
    bool spd_managed;
    int16_t hdg;
    bool hdg_managed;
    int32_t alt;
    bool alt_managed;
    int16_t vs;
    bool ap1_active;
    bool ap2_active;
    bool athr_active;
    bool loc_active;
    bool appr_active;
    bool exped_active;
    bool metric_alt;
};

// Get current FCU state
FCUState* get_fcu_state();

// Update display values
void fcu_update_spd_display(int16_t value, bool managed);
void fcu_update_hdg_display(int16_t value, bool managed);
void fcu_update_alt_display(int32_t value, bool managed);
void fcu_update_vs_display(int16_t value);
