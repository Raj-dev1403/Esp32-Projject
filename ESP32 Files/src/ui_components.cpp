/**
 * @file ui_components.cpp
 * @brief UI Components Library Implementation
 * @version 1.0
 * @date 2024
 */

#include "ui_components.h"
#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ==================== FCU KNOB IMPLEMENTATION ====================

static void fcu_knob_drag_cb(lv_event_t* e) {
    fcu_knob_t* knob = (fcu_knob_t*)lv_event_get_user_data(e);
    
    lv_indev_t* indev = lv_indev_get_act();
    lv_point_t vect;
    lv_indev_get_vect(indev, &vect);
    
    // Horizontal drag = value change
    if (abs(vect.x) > abs(vect.y)) {
        int32_t change = vect.x / 5;
        int32_t new_value = knob->value + (change * knob->step);
        
        // Clamp to min/max
        if (new_value < knob->min) new_value = knob->min;
        if (new_value > knob->max) new_value = knob->max;
        
        if (new_value != knob->value) {
            ui_fcu_knob_set_value(knob, new_value);
            if (knob->onChange) {
                knob->onChange(new_value);
            }
        }
    }
}

static void fcu_knob_click_cb(lv_event_t* e) {
    fcu_knob_t* knob = (fcu_knob_t*)lv_event_get_user_data(e);
    
    lv_point_t point;
    lv_indev_get_point(lv_indev_get_act(), &point);
    
    lv_coord_t knob_y = lv_obj_get_y(knob->knob_body);
    lv_coord_t knob_h = lv_obj_get_height(knob->knob_body);
    lv_coord_t relative_y = point.y - knob_y;
    
    // Top half = PUSH, Bottom half = PULL
    if (relative_y < knob_h / 2) {
        if (knob->onPush) {
            knob->onPush();
            Serial.println("[FCU KNOB] PUSH");
        }
    } else {
        if (knob->onPull) {
            knob->onPull();
            Serial.println("[FCU KNOB] PULL");
        }
    }
}

fcu_knob_t* ui_create_fcu_knob(lv_obj_t* parent, 
                                const char* label, 
                                const char* label2,
                                int32_t min, 
                                int32_t max, 
                                int32_t step,
                                int32_t initial_value,
                                bool has_selector) {
    
    fcu_knob_t* knob = (fcu_knob_t*)malloc(sizeof(fcu_knob_t));
    if (!knob) return NULL;
    
    memset(knob, 0, sizeof(fcu_knob_t));
    knob->value = initial_value;
    knob->min = min;
    knob->max = max;
    knob->step = step;
    
    // Main container
    knob->container = lv_obj_create(parent);
    lv_obj_set_size(knob->container, 86, 120);
    lv_obj_set_style_bg_opa(knob->container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(knob->container, 0, 0);
    lv_obj_set_style_pad_all(knob->container, 0, 0);
    lv_obj_set_flex_flow(knob->container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(knob->container, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // Labels
    if (label) {
        lv_obj_t* lbl1 = lv_label_create(knob->container);
        lv_label_set_text(lbl1, label);
        lv_obj_set_style_text_color(lbl1, lv_color_hex(0x9ca3af), 0);
        lv_obj_set_style_text_font(lbl1, &lv_font_montserrat_10, 0);
    }
    if (label2) {
        lv_obj_t* lbl2 = lv_label_create(knob->container);
        lv_label_set_text(lbl2, label2);
        lv_obj_set_style_text_color(lbl2, lv_color_hex(0x9ca3af), 0);
        lv_obj_set_style_text_font(lbl2, &lv_font_montserrat_10, 0);
    }
    
    // Knob base ring
    lv_obj_t* knob_base = lv_obj_create(knob->container);
    lv_obj_set_size(knob_base, 86, 86);
    lv_obj_set_style_radius(knob_base, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(knob_base, lv_color_hex(UI_COLOR_KNOB_BASE), 0);
    lv_obj_set_style_border_color(knob_base, lv_color_hex(0x555555), 0);
    lv_obj_set_style_border_width(knob_base, 2, 0);
    
    // Selector notch
    if (has_selector) {
        lv_obj_t* selector = lv_obj_create(knob_base);
        lv_obj_set_size(selector, 32, 16);
        lv_obj_set_style_bg_color(selector, lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_border_color(selector, lv_color_hex(0x555555), 0);
        lv_obj_set_style_border_width(selector, 1, 0);
        lv_obj_set_style_radius(selector, 4, 0);
        lv_obj_align(selector, LV_ALIGN_TOP_MID, 0, -12);
        
        lv_obj_t* sel_line = lv_obj_create(selector);
        lv_obj_set_size(sel_line, 2, 8);
        lv_obj_set_style_bg_color(sel_line, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_bg_opa(sel_line, LV_OPA_60, 0);
        lv_obj_set_style_border_width(sel_line, 0, 0);
        lv_obj_center(sel_line);
    }
    
    // Knob body
    knob->knob_body = lv_obj_create(knob_base);
    lv_obj_set_size(knob->knob_body, 56, 56);
    lv_obj_set_style_radius(knob->knob_body, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(knob->knob_body, lv_color_hex(UI_COLOR_KNOB_BODY), 0);
    lv_obj_set_style_border_color(knob->knob_body, lv_color_hex(0x94a3b8), 0);
    lv_obj_set_style_border_width(knob->knob_body, 4, 0);
    lv_obj_set_style_border_side(knob->knob_body, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_center(knob->knob_body);
    
    // Indicator line
    lv_obj_t* indicator = lv_obj_create(knob->knob_body);
    lv_obj_set_size(indicator, 5, 24);
    lv_obj_set_style_bg_color(indicator, lv_color_white(), 0);
    lv_obj_set_style_radius(indicator, 2, 0);
    lv_obj_set_style_border_color(indicator, lv_color_hex(0xd1d5db), 0);
    lv_obj_set_style_border_width(indicator, 1, 0);
    lv_obj_align(indicator, LV_ALIGN_TOP_MID, 0, 4);
    
    // Pull/Push labels
    lv_obj_t* label_row = lv_obj_create(knob->container);
    lv_obj_set_size(label_row, 86, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(label_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(label_row, 0, 0);
    lv_obj_set_flex_flow(label_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(label_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(label_row, 4, 0);
    lv_obj_set_style_pad_top(label_row, 4, 0);
    
    lv_obj_t* lbl_pull = lv_label_create(label_row);
    lv_label_set_text(lbl_pull, "PULL");
    lv_obj_set_style_text_color(lbl_pull, lv_color_hex(0x6b7280), 0);
    lv_obj_set_style_text_font(lbl_pull, &lv_font_montserrat_10, 0);
    
    lv_obj_t* lbl_push = lv_label_create(label_row);
    lv_label_set_text(lbl_push, "PUSH");
    lv_obj_set_style_text_color(lbl_push, lv_color_hex(0x6b7280), 0);
    lv_obj_set_style_text_font(lbl_push, &lv_font_montserrat_10, 0);
    
    // Events
    lv_obj_add_event_cb(knob->knob_body, fcu_knob_drag_cb, LV_EVENT_PRESSING, knob);
    lv_obj_add_event_cb(knob->knob_body, fcu_knob_click_cb, LV_EVENT_CLICKED, knob);
    lv_obj_add_flag(knob->knob_body, LV_OBJ_FLAG_CLICKABLE);
    
    return knob;
}

void ui_fcu_knob_set_value(fcu_knob_t* knob, int32_t value) {
    if (!knob) return;
    
    if (value < knob->min) value = knob->min;
    if (value > knob->max) value = knob->max;
    
    knob->value = value;
    
    // Rotate visual
    int32_t range = knob->max - knob->min;
    int32_t angle = ((value - knob->min) * 360) / range;
    lv_obj_set_style_transform_angle(knob->knob_body, angle * 10, 0);
}

int32_t ui_fcu_knob_get_value(fcu_knob_t* knob) {
    return knob ? knob->value : 0;
}

void ui_fcu_knob_set_callback(fcu_knob_t* knob, 
                               void (*onChange)(int32_t),
                               void (*onPush)(void),
                               void (*onPull)(void)) {
    if (!knob) return;
    knob->onChange = onChange;
    knob->onPush = onPush;
    knob->onPull = onPull;
}

void ui_fcu_knob_delete(fcu_knob_t* knob) {
    if (!knob) return;
    if (knob->container) {
        lv_obj_del(knob->container);
    }
    free(knob);
}

// ==================== POINTER KNOB IMPLEMENTATION ====================

static void pointer_knob_click_cb(lv_event_t* e) {
    pointer_knob_t* knob = (pointer_knob_t*)lv_event_get_user_data(e);
    
    // Cycle to next option
    knob->current_index = (knob->current_index + 1) % knob->option_count;
    
    // Update pointer rotation
    int32_t step_angle = 30; // degrees between each option
    int32_t start_angle = -((knob->option_count - 1) * step_angle) / 2;
    int32_t rotation = start_angle + (knob->current_index * step_angle);
    
    lv_obj_set_style_transform_angle(knob->pointer, rotation * 10, 0);
    
    if (knob->onChange) {
        knob->onChange(knob->current_index);
    }
    
    Serial.printf("[POINTER KNOB] Selected: %s (index %d)\n", 
                  knob->options[knob->current_index], knob->current_index);
}

pointer_knob_t* ui_create_pointer_knob(lv_obj_t* parent,
                                        const char* label,
                                        const char** options,
                                        uint8_t option_count,
                                        uint8_t initial_index) {
    
    pointer_knob_t* knob = (pointer_knob_t*)malloc(sizeof(pointer_knob_t));
    if (!knob) return NULL;
    
    memset(knob, 0, sizeof(pointer_knob_t));
    knob->options = options;
    knob->option_count = option_count;
    knob->current_index = initial_index;
    
    // Container
    knob->container = lv_obj_create(parent);
    lv_obj_set_size(knob->container, 100, 140);
    lv_obj_set_style_bg_opa(knob->container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(knob->container, 0, 0);
    lv_obj_set_flex_flow(knob->container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(knob->container, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // Label
    if (label) {
        lv_obj_t* lbl = lv_label_create(knob->container);
        lv_label_set_text(lbl, label);
        lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COLOR_AMBER), 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
    }
    
    // Knob base with tick marks
    lv_obj_t* knob_base = lv_obj_create(knob->container);
    lv_obj_set_size(knob_base, 90, 90);
    lv_obj_set_style_radius(knob_base, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(knob_base, lv_color_hex(UI_COLOR_KNOB_BASE), 0);
    lv_obj_set_style_border_color(knob_base, lv_color_hex(0x555555), 0);
    lv_obj_set_style_border_width(knob_base, 2, 0);
    
    // Create tick marks with labels
    int32_t step_angle = 30;
    int32_t start_angle = -((option_count - 1) * step_angle) / 2;
    
    for (uint8_t i = 0; i < option_count; i++) {
        int32_t angle = start_angle + (i * step_angle);
        
        // Tick mark
        lv_obj_t* tick = lv_obj_create(knob_base);
        lv_obj_set_size(tick, 2, 8);
        lv_obj_set_style_bg_color(tick, lv_color_hex(UI_COLOR_AMBER), 0);
        lv_obj_set_style_border_width(tick, 0, 0);
        lv_obj_set_style_radius(tick, 0, 0);
        
        // Position tick on circle edge
        float rad = angle * 3.14159f / 180.0f;
        int16_t x = 45 + (int16_t)(38 * sin(rad));
        int16_t y = 45 - (int16_t)(38 * cos(rad));
        lv_obj_set_pos(tick, x - 1, y - 4);
        
        // Option label
        lv_obj_t* opt_lbl = lv_label_create(knob_base);
        lv_label_set_text(opt_lbl, options[i]);
        lv_obj_set_style_text_color(opt_lbl, lv_color_hex(0x9ca3af), 0);
        lv_obj_set_style_text_font(opt_lbl, &lv_font_montserrat_10, 0);
        
        int16_t lbl_x = 45 + (int16_t)(55 * sin(rad));
        int16_t lbl_y = 45 - (int16_t)(55 * cos(rad));
        lv_obj_set_pos(opt_lbl, lbl_x - 10, lbl_y - 6);
    }
    
    // Pointer (triangle)
    knob->pointer = lv_obj_create(knob_base);
    lv_obj_set_size(knob->pointer, 30, 40);
    lv_obj_set_style_bg_color(knob->pointer, lv_color_hex(UI_COLOR_KNOB_BODY), 0);
    lv_obj_set_style_border_width(knob->pointer, 1, 0);
    lv_obj_set_style_border_color(knob->pointer, lv_color_hex(0x666666), 0);
    lv_obj_set_style_radius(knob->pointer, 5, 0);
    lv_obj_center(knob->pointer);
    
    // Set initial rotation
    int32_t rotation = start_angle + (initial_index * step_angle);
    lv_obj_set_style_transform_angle(knob->pointer, rotation * 10, 0);
    
    // Event
    lv_obj_add_event_cb(knob_base, pointer_knob_click_cb, LV_EVENT_CLICKED, knob);
    lv_obj_add_flag(knob_base, LV_OBJ_FLAG_CLICKABLE);
    
    return knob;
}

void ui_pointer_knob_set_index(pointer_knob_t* knob, uint8_t index) {
    if (!knob || index >= knob->option_count) return;
    
    knob->current_index = index;
    
    int32_t step_angle = 30;
    int32_t start_angle = -((knob->option_count - 1) * step_angle) / 2;
    int32_t rotation = start_angle + (index * step_angle);
    
    lv_obj_set_style_transform_angle(knob->pointer, rotation * 10, 0);
}

uint8_t ui_pointer_knob_get_index(pointer_knob_t* knob) {
    return knob ? knob->current_index : 0;
}

void ui_pointer_knob_set_callback(pointer_knob_t* knob, void (*onChange)(uint8_t)) {
    if (!knob) return;
    knob->onChange = onChange;
}

void ui_pointer_knob_delete(pointer_knob_t* knob) {
    if (!knob) return;
    if (knob->container) {
        lv_obj_del(knob->container);
    }
    free(knob);
}

// ==================== ECAM KNOB IMPLEMENTATION ====================

static void ecam_knob_click_cb(lv_event_t* e) {
    ecam_knob_t* knob = (ecam_knob_t*)lv_event_get_user_data(e);
    
    // Increment by 25%
    uint8_t new_value = (knob->value + 25) > 100 ? 0 : knob->value + 25;
    ui_ecam_knob_set_value(knob, new_value);
    
    if (knob->onChange) {
        knob->onChange(new_value);
    }
}

ecam_knob_t* ui_create_ecam_knob(lv_obj_t* parent,
                                  const char* label,
                                  const char* sub_label,
                                  uint8_t initial_value) {
    
    ecam_knob_t* knob = (ecam_knob_t*)malloc(sizeof(ecam_knob_t));
    if (!knob) return NULL;
    
    memset(knob, 0, sizeof(ecam_knob_t));
    knob->value = initial_value > 100 ? 100 : initial_value;
    
    // Container
    knob->container = lv_obj_create(parent);
    lv_obj_set_size(knob->container, 80, 120);
    lv_obj_set_style_bg_opa(knob->container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(knob->container, 0, 0);
    lv_obj_set_flex_flow(knob->container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(knob->container, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // Labels
    if (label) {
        lv_obj_t* lbl = lv_label_create(knob->container);
        lv_label_set_text(lbl, label);
        lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COLOR_AMBER), 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, 0);
    }
    if (sub_label) {
        lv_obj_t* sub_lbl = lv_label_create(knob->container);
        lv_label_set_text(sub_lbl, sub_label);
        lv_obj_set_style_text_color(sub_lbl, lv_color_hex(0x9ca3af), 0);
        lv_obj_set_style_text_font(sub_lbl, &lv_font_montserrat_10, 0);
    }
    
    // Arc indicator
    knob->arc = lv_arc_create(knob->container);
    lv_obj_set_size(knob->arc, 70, 70);
    lv_arc_set_rotation(knob->arc, 135);
    lv_arc_set_bg_angles(knob->arc, 0, 270);
    lv_arc_set_range(knob->arc, 0, 100);
    lv_arc_set_value(knob->arc, initial_value);
    lv_obj_set_style_arc_color(knob->arc, lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_set_style_arc_color(knob->arc, lv_color_hex(UI_COLOR_AMBER), LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(knob->arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_width(knob->arc, 8, LV_PART_INDICATOR);
    lv_obj_remove_style(knob->arc, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(knob->arc, LV_OBJ_FLAG_CLICKABLE);
    
    // Event
    lv_obj_add_event_cb(knob->arc, ecam_knob_click_cb, LV_EVENT_CLICKED, knob);
    lv_obj_add_flag(knob->arc, LV_OBJ_FLAG_CLICKABLE);
    
    return knob;
}

void ui_ecam_knob_set_value(ecam_knob_t* knob, uint8_t value) {
    if (!knob) return;
    
    if (value > 100) value = 100;
    knob->value = value;
    
    if (knob->arc) {
        lv_arc_set_value(knob->arc, value);
    }
}

uint8_t ui_ecam_knob_get_value(ecam_knob_t* knob) {
    return knob ? knob->value : 0;
}

void ui_ecam_knob_set_callback(ecam_knob_t* knob, void (*onChange)(uint8_t)) {
    if (!knob) return;
    knob->onChange = onChange;
}

void ui_ecam_knob_delete(ecam_knob_t* knob) {
    if (!knob) return;
    if (knob->container) {
        lv_obj_del(knob->container);
    }
    free(knob);
}

// ==================== SILVER TOGGLE IMPLEMENTATION ====================

static void toggle_click_cb(lv_event_t* e) {
    silver_toggle_t* toggle = (silver_toggle_t*)lv_event_get_user_data(e);
    
    toggle->position = (toggle->position + 1) % (toggle->max_position + 1);
    
    // Update visual position
    lv_coord_t pos_offsets[] = {-15, 0, 15}; // RENAMED from 'positions' to 'pos_offsets'
    lv_obj_set_y(toggle->switch_body, pos_offsets[toggle->position]);
    
    if (toggle->onChange) {
        toggle->onChange(toggle->position);
    }
    
    Serial.printf("[TOGGLE] Position: %d\n", toggle->position);
}

silver_toggle_t* ui_create_silver_toggle(lv_obj_t* parent,
                                          const char* label,
                                          uint8_t positions,
                                          uint8_t initial_pos) {
    
    silver_toggle_t* toggle = (silver_toggle_t*)malloc(sizeof(silver_toggle_t));
    if (!toggle) return NULL;
    
    memset(toggle, 0, sizeof(silver_toggle_t));
    toggle->max_position = positions - 1;
    toggle->position = initial_pos > toggle->max_position ? 0 : initial_pos;
    
    // Container
    toggle->container = lv_obj_create(parent);
    lv_obj_set_size(toggle->container, 50, 100);
    lv_obj_set_style_bg_opa(toggle->container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(toggle->container, 0, 0);
    
    // Toggle track
    lv_obj_t* track = lv_obj_create(toggle->container);
    lv_obj_set_size(track, 20, 60);
    lv_obj_set_style_bg_color(track, lv_color_hex(0x2a2a2a), 0);
    lv_obj_set_style_border_color(track, lv_color_hex(0x555555), 0);
    lv_obj_set_style_border_width(track, 1, 0);
    lv_obj_set_style_radius(track, 10, 0);
    lv_obj_center(track);
    
    // Toggle switch body (silver)
    toggle->switch_body = lv_obj_create(track);
    lv_obj_set_size(toggle->switch_body, 18, 25);
    lv_obj_set_style_bg_color(toggle->switch_body, lv_color_hex(0xc0c0c0), 0);
    lv_obj_set_style_border_color(toggle->switch_body, lv_color_hex(0x888888), 0);
    lv_obj_set_style_border_width(toggle->switch_body, 1, 0);
    lv_obj_set_style_radius(toggle->switch_body, 4, 0);
    lv_obj_center(toggle->switch_body);
    
    // Set initial position (RENAMED variable)
    lv_coord_t pos_offsets[] = {-15, 0, 15};
    lv_obj_set_y(toggle->switch_body, pos_offsets[toggle->position]);
    
    // Label
    if (label) {
        lv_obj_t* lbl = lv_label_create(toggle->container);
        lv_label_set_text(lbl, label);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0x9ca3af), 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, 0);
        lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, 0);
    }
    
    // Event
    lv_obj_add_event_cb(track, toggle_click_cb, LV_EVENT_CLICKED, toggle);
    lv_obj_add_flag(track, LV_OBJ_FLAG_CLICKABLE);
    
    return toggle;
}

void ui_silver_toggle_set_position(silver_toggle_t* toggle, uint8_t position) {
    if (!toggle || position > toggle->max_position) return;
    
    toggle->position = position;
    
    lv_coord_t pos_offsets[] = {-15, 0, 15}; // RENAMED
    lv_obj_set_y(toggle->switch_body, pos_offsets[position]);
}


// ==================== GEAR INDICATOR IMPLEMENTATION ====================

gear_indicator_t* ui_create_gear_indicator(lv_obj_t* parent,
                                            const char* label,
                                            lv_color_t color,
                                            bool initial_state) {
    
    gear_indicator_t* indicator = (gear_indicator_t*)malloc(sizeof(gear_indicator_t));
    if (!indicator) return NULL;
    
    memset(indicator, 0, sizeof(gear_indicator_t));
    indicator->color = color;
    indicator->is_on = initial_state;
    
    // Container
    indicator->container = lv_obj_create(parent);
    lv_obj_set_size(indicator->container, 50, 70);
    lv_obj_set_style_bg_opa(indicator->container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(indicator->container, 0, 0);
    lv_obj_set_flex_flow(indicator->container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(indicator->container, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // LED circle
    indicator->led = lv_obj_create(indicator->container);
    lv_obj_set_size(indicator->led, 40, 40);
    lv_obj_set_style_radius(indicator->led, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(indicator->led, color, 0);
    lv_obj_set_style_bg_opa(indicator->led, initial_state ? LV_OPA_COVER : LV_OPA_20, 0);
    lv_obj_set_style_border_color(indicator->led, color, 0);
    lv_obj_set_style_border_width(indicator->led, 2, 0);
    
    if (initial_state) {
        lv_obj_set_style_shadow_width(indicator->led, 10, 0);
        lv_obj_set_style_shadow_color(indicator->led, color, 0);
        lv_obj_set_style_shadow_opa(indicator->led, LV_OPA_70, 0);
    }
    
    // Label
    if (label) {
        lv_obj_t* lbl = lv_label_create(indicator->container);
        lv_label_set_text(lbl, label);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0x9ca3af), 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, 0);
    }
    
    return indicator;
}

void ui_gear_indicator_set_state(gear_indicator_t* indicator, bool is_on) {
    if (!indicator || !indicator->led) return;
    
    indicator->is_on = is_on;
    
    lv_obj_set_style_bg_opa(indicator->led, is_on ? LV_OPA_COVER : LV_OPA_20, 0);
    lv_obj_set_style_shadow_width(indicator->led, is_on ? 10 : 0, 0);
}

bool ui_gear_indicator_get_state(gear_indicator_t* indicator) {
    return indicator ? indicator->is_on : false;
}

void ui_gear_indicator_delete(gear_indicator_t* indicator) {
    if (!indicator) return;
    if (indicator->container) {
        lv_obj_del(indicator->container);
    }
    free(indicator);
}


// ==================== BOTTOM BAR IMPLEMENTATION ====================

static void bottom_bar_home_cb(lv_event_t* e) {
    bottom_bar_t* bar = (bottom_bar_t*)lv_event_get_user_data(e);
    if (bar && bar->onHome) {
        bar->onHome();
    }
}

static void bottom_bar_settings_cb(lv_event_t* e) {
    bottom_bar_t* bar = (bottom_bar_t*)lv_event_get_user_data(e);
    if (bar && bar->onSettings) {
        bar->onSettings();
    }
}

bottom_bar_t* ui_create_bottom_bar(lv_obj_t* parent) {
    bottom_bar_t* bar = (bottom_bar_t*)malloc(sizeof(bottom_bar_t));
    if (!bar) return NULL;
    
    memset(bar, 0, sizeof(bottom_bar_t));
    
    // Main container (sticky bottom)
    bar->container = lv_obj_create(parent);
    lv_obj_set_size(bar->container, LV_PCT(100), 60);
    lv_obj_align(bar->container, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(bar->container, lv_color_hex(0x0f0f0f), 0);
    lv_obj_set_style_border_color(bar->container, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_border_opa(bar->container, LV_OPA_10, 0);
    lv_obj_set_style_border_width(bar->container, 1, 0);
    lv_obj_set_style_border_side(bar->container, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_pad_hor(bar->container, 16, 0);
    lv_obj_set_style_radius(bar->container, 0, 0);
    lv_obj_clear_flag(bar->container, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_set_flex_flow(bar->container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar->container, LV_FLEX_ALIGN_SPACE_BETWEEN, 
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // LEFT: Status group
    lv_obj_t* left_group = lv_obj_create(bar->container);
    lv_obj_set_size(left_group, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(left_group, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(left_group, 0, 0);
    lv_obj_set_style_pad_all(left_group, 0, 0);
    lv_obj_set_flex_flow(left_group, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(left_group, 20, 0);
    
    // Connection status
    bar->status_label = lv_label_create(left_group);
    lv_label_set_text(bar->status_label, LV_SYMBOL_WIFI " CONNECTED");
    lv_obj_set_style_text_color(bar->status_label, lv_color_hex(UI_COLOR_GREEN), 0);
    lv_obj_set_style_text_font(bar->status_label, &lv_font_montserrat_14, 0);
    
    // Aircraft indicator
    bar->aircraft_label = lv_label_create(left_group);
    lv_label_set_text(bar->aircraft_label, "ACFT: A320");
    lv_obj_set_style_text_color(bar->aircraft_label, lv_color_hex(UI_COLOR_AMBER), 0);
    lv_obj_set_style_text_font(bar->aircraft_label, &lv_font_montserrat_14, 0);
    
    // Panel indicator
    bar->panel_label = lv_label_create(left_group);
    lv_label_set_text(bar->panel_label, "PANEL: HOME");
    lv_obj_set_style_text_color(bar->panel_label, lv_color_hex(UI_COLOR_CYAN), 0);
    lv_obj_set_style_text_font(bar->panel_label, &lv_font_montserrat_14, 0);
    
    // RIGHT: Navigation buttons
    lv_obj_t* right_group = lv_obj_create(bar->container);
    lv_obj_set_size(right_group, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(right_group, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(right_group, 0, 0);
    lv_obj_set_style_pad_all(right_group, 0, 0);
    lv_obj_set_flex_flow(right_group, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(right_group, 10, 0);
    
    // Settings button
    bar->btn_settings = lv_btn_create(right_group);
    lv_obj_set_size(bar->btn_settings, 110, 40);
    lv_obj_set_style_bg_color(bar->btn_settings, lv_color_hex(0x1a1a1a), 0);
    lv_obj_set_style_border_color(bar->btn_settings, lv_color_hex(0x555555), 0);
    lv_obj_set_style_border_width(bar->btn_settings, 1, 0);
    lv_obj_set_style_radius(bar->btn_settings, 8, 0);
    
    lv_obj_t* lbl_settings = lv_label_create(bar->btn_settings);
    lv_label_set_text(lbl_settings, LV_SYMBOL_SETTINGS " SETTINGS");
    lv_obj_set_style_text_color(lbl_settings, lv_color_hex(0x9ca3af), 0);
    lv_obj_set_style_text_font(lbl_settings, &lv_font_montserrat_12, 0);
    lv_obj_center(lbl_settings);
    
    lv_obj_add_event_cb(bar->btn_settings, bottom_bar_settings_cb, LV_EVENT_CLICKED, bar);
    
    // Home button (accented)
    bar->btn_home = lv_btn_create(right_group);
    lv_obj_set_size(bar->btn_home, 100, 40);
    lv_obj_set_style_bg_color(bar->btn_home, lv_color_hex(UI_COLOR_AMBER), 0);
    lv_obj_set_style_border_width(bar->btn_home, 0, 0);
    lv_obj_set_style_radius(bar->btn_home, 8, 0);
    
    lv_obj_t* lbl_home = lv_label_create(bar->btn_home);
    lv_label_set_text(lbl_home, LV_SYMBOL_HOME " HOME");
    lv_obj_set_style_text_color(lbl_home, lv_color_black(), 0);
    lv_obj_set_style_text_font(lbl_home, &lv_font_montserrat_14, 0);
    lv_obj_center(lbl_home);
    
    lv_obj_add_event_cb(bar->btn_home, bottom_bar_home_cb, LV_EVENT_CLICKED, bar);
    
    Serial.println("[BOTTOM BAR] Created");
    
    return bar;
}

void ui_bottom_bar_set_panel(bottom_bar_t* bar, const char* panel_name) {
    if (!bar || !bar->panel_label) return;
    lv_label_set_text_fmt(bar->panel_label, "PANEL: %s", panel_name);
}

void ui_bottom_bar_set_aircraft(bottom_bar_t* bar, const char* aircraft_name) {
    if (!bar || !bar->aircraft_label) return;
    lv_label_set_text_fmt(bar->aircraft_label, "ACFT: %s", aircraft_name);
}

void ui_bottom_bar_set_connection(bottom_bar_t* bar, bool connected) {
    if (!bar || !bar->status_label) return;
    
    if (connected) {
        lv_label_set_text(bar->status_label, LV_SYMBOL_WIFI " CONNECTED");
        lv_obj_set_style_text_color(bar->status_label, lv_color_hex(UI_COLOR_GREEN), 0);
    } else {
        lv_label_set_text(bar->status_label, LV_SYMBOL_CLOSE " DISCONNECTED");
        lv_obj_set_style_text_color(bar->status_label, lv_color_hex(UI_COLOR_RED), 0);
    }
}

void ui_bottom_bar_set_callbacks(bottom_bar_t* bar, 
                                  void (*onHome)(void),
                                  void (*onSettings)(void)) {
    if (!bar) return;
    bar->onHome = onHome;
    bar->onSettings = onSettings;
}

void ui_bottom_bar_delete(bottom_bar_t* bar) {
    if (!bar) return;
    if (bar->container) {
        lv_obj_del(bar->container);
    }
    free(bar);
}

// ==================== AIRCRAFT SELECTOR IMPLEMENTATION ====================

static const char* aircraft_names[] = {
    "A320",
    "A330", 
    "A340",
    "A350",
    "A380",
    "B737",
    "B777",
    "ATR72"
};

static const char* aircraft_labels[] = {
    "A320 FAMILY",
    "AIRBUS A330",
    "AIRBUS A340",
    "AIRBUS A350",
    "AIRBUS A380",
    "BOEING 737",
    "BOEING 777",
    "ATR 72-600"
};

const char* ui_get_aircraft_name(aircraft_id_t aircraft) {
    if (aircraft >= AIRCRAFT_COUNT_ALL) return "UNKNOWN";
    return aircraft_names[aircraft];
}

static void aircraft_card_cb(lv_event_t* e) {
    aircraft_selector_t* selector = (aircraft_selector_t*)lv_event_get_user_data(e);
    lv_obj_t* btn = lv_event_get_target(e);
    
    // Find which button was clicked
    for (uint8_t i = 0; i < AIRCRAFT_COUNT_ALL; i++) {
        if (selector->card_buttons[i] == btn) {
            ui_aircraft_selector_set_aircraft(selector, (aircraft_id_t)i);
            
            if (selector->onAircraftChange) {
                selector->onAircraftChange((aircraft_id_t)i);
            }
            break;
        }
    }
}

aircraft_selector_t* ui_create_aircraft_selector(lv_obj_t* parent, 
                                                  aircraft_id_t initial_aircraft) {
    
    aircraft_selector_t* selector = (aircraft_selector_t*)malloc(sizeof(aircraft_selector_t));
    if (!selector) return NULL;
    
    memset(selector, 0, sizeof(aircraft_selector_t));
    selector->selected_aircraft = initial_aircraft;
    
    // Main scrollable container
    selector->container = lv_obj_create(parent);
    lv_obj_set_size(selector->container, LV_PCT(100), 120);
    lv_obj_set_style_bg_opa(selector->container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(selector->container, 0, 0);
    lv_obj_set_style_pad_all(selector->container, 12, 0);
    lv_obj_set_flex_flow(selector->container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(selector->container, LV_FLEX_ALIGN_START, 
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(selector->container, 12, 0);
    lv_obj_set_scroll_dir(selector->container, LV_DIR_HOR);
    
    // Create aircraft cards
    for (uint8_t i = 0; i < AIRCRAFT_COUNT_ALL; i++) {
        lv_obj_t* card = lv_btn_create(selector->container);
        selector->card_buttons[i] = card;
        
        lv_obj_set_size(card, 180, 96);
        lv_obj_set_style_radius(card, 12, 0);
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_all(card, 12, 0);
        
        // Default style
        lv_obj_set_style_bg_color(card, lv_color_hex(0x1a1a1a), 0);
        lv_obj_set_style_border_color(card, lv_color_hex(0x4a4a4a), 0);
        lv_obj_set_style_border_width(card, 2, 0);
        
        // Selected style
        lv_obj_set_style_bg_color(card, lv_color_hex(0x2a2a2a), LV_STATE_CHECKED);
        lv_obj_set_style_border_color(card, lv_color_hex(UI_COLOR_AMBER), LV_STATE_CHECKED);
        lv_obj_set_style_shadow_width(card, 15, LV_STATE_CHECKED);
        lv_obj_set_style_shadow_color(card, lv_color_hex(UI_COLOR_AMBER), LV_STATE_CHECKED);
        lv_obj_set_style_shadow_opa(card, LV_OPA_30, LV_STATE_CHECKED);
        
        // Icon
        lv_obj_t* icon = lv_label_create(card);
        lv_label_set_text(icon, LV_SYMBOL_UP); // Airplane icon
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(icon, lv_color_hex(0x888888), 0);
        lv_obj_set_style_text_color(icon, lv_color_hex(UI_COLOR_AMBER), LV_STATE_CHECKED);
        
        // Label
        lv_obj_t* label = lv_label_create(card);
        lv_label_set_text(label, aircraft_labels[i]);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(label, lv_color_hex(0x9ca3af), 0);
        lv_obj_set_style_text_color(label, lv_color_hex(UI_COLOR_WHITE), LV_STATE_CHECKED);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        
        // "SELECTED" badge (only visible when checked)
        lv_obj_t* badge = lv_label_create(card);
        lv_label_set_text(badge, "SELECTED");
        lv_obj_set_style_text_font(badge, &lv_font_montserrat_10, 0);
        lv_obj_set_style_text_color(badge, lv_color_hex(UI_COLOR_AMBER), 0);
        lv_obj_add_flag(badge, LV_OBJ_FLAG_HIDDEN);
        
        // Set initial selection
        if (i == initial_aircraft) {
            lv_obj_add_state(card, LV_STATE_CHECKED);
            lv_obj_clear_flag(badge, LV_OBJ_FLAG_HIDDEN);
        }
        
        // Event
        lv_obj_add_event_cb(card, aircraft_card_cb, LV_EVENT_CLICKED, selector);
    }
    
    Serial.println("[AIRCRAFT SELECTOR] Created");
    
    return selector;
}

void ui_aircraft_selector_set_aircraft(aircraft_selector_t* selector, 
                                        aircraft_id_t aircraft) {
    if (!selector || aircraft >= AIRCRAFT_COUNT_ALL) return;
    
    // Clear all selections
    for (uint8_t i = 0; i < AIRCRAFT_COUNT_ALL; i++) {
        lv_obj_t* card = selector->card_buttons[i];
        lv_obj_clear_state(card, LV_STATE_CHECKED);
        
        // Hide badge
        lv_obj_t* badge = lv_obj_get_child(card, 2); // 3rd child
        if (badge) {
            lv_obj_add_flag(badge, LV_OBJ_FLAG_HIDDEN);
        }
    }
    
    // Set new selection
    lv_obj_t* selected_card = selector->card_buttons[aircraft];
    lv_obj_add_state(selected_card, LV_STATE_CHECKED);
    
    // Show badge
    lv_obj_t* badge = lv_obj_get_child(selected_card, 2);
    if (badge) {
        lv_obj_clear_flag(badge, LV_OBJ_FLAG_HIDDEN);
    }
    
    selector->selected_aircraft = aircraft;
    
    Serial.printf("[AIRCRAFT SELECTOR] Selected: %s\n", aircraft_labels[aircraft]);
}

aircraft_id_t ui_aircraft_selector_get_aircraft(aircraft_selector_t* selector) {
    return selector ? selector->selected_aircraft : AIRCRAFT_A320;
}

void ui_aircraft_selector_set_callback(aircraft_selector_t* selector,
                                        void (*onAircraftChange)(aircraft_id_t)) {
    if (!selector) return;
    selector->onAircraftChange = onAircraftChange;
}

void ui_aircraft_selector_delete(aircraft_selector_t* selector) {
    if (!selector) return;
    if (selector->container) {
        lv_obj_del(selector->container);
    }
    free(selector);
}
