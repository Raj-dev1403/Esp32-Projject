/**
 * @file main.cpp
 * @brief ESP32-S3 CrowPanel HMI - Main Entry Point with Debug
 */

#include "pins_config.h"
#include "LovyanGFX_Driver.h"
#include <Wire.h>
#include <SPI.h>
#include <lvgl.h>
#include "TCA9534.h"
#include <ArduinoJson.h>
#include "ui.h"
#include "a320/a320_overhead.h"

// ==================== HARDWARE ====================
TCA9534 ioex;
LGFX gfx;

// ==================== LVGL DISPLAY BUFFERS ====================
static lv_disp_draw_buf_t draw_buf;
static lv_color_t *buf;
static lv_color_t *buf1;
uint16_t touchX, touchY;

// ==================== COMMUNICATION ====================
#define SERIAL_BUFFER_SIZE 2048  // Increased for large JSON
static char serial_buffer[SERIAL_BUFFER_SIZE];
static size_t serial_index = 0;
static unsigned long last_serial_time = 0;

// ==================== DISPLAY CALLBACK ====================
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
    if (gfx.getStartCount() == 0) {
        gfx.endWrite();
    }
    gfx.pushImageDMA(area->x1, area->y1,
                     area->x2 - area->x1 + 1,
                     area->y2 - area->y1 + 1,
                     (lgfx::rgb565_t *)&color_p->full);
    lv_disp_flush_ready(disp);
}

// ==================== TOUCH CALLBACK ====================
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
    data->state = LV_INDEV_STATE_REL;
    bool touched = gfx.getTouch(&touchX, &touchY);
    if (touched) {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = touchX;
        data->point.y = touchY;
    }
}

// ==================== BUTTON NAME MAPPING (FIXED) ====================
overhead_btn_id_t map_button_name(const char* name) {
    // Match Python names EXACTLY (with underscores)
    if (strcmp(name, "GPWS") == 0) return BTN_GPWS;
    if (strcmp(name, "OXYGEN") == 0) return BTN_OXYGEN;
    if (strcmp(name, "BAT1") == 0) return BTN_BAT1;
    if (strcmp(name, "BAT2") == 0) return BTN_BAT2;
    if (strcmp(name, "EXT_PWR") == 0) return BTN_EXT_PWR;  // FIXED: underscore
    if (strcmp(name, "FUEL_L1") == 0) return BTN_FUEL_L1;  // FIXED: underscore
    if (strcmp(name, "FUEL_L2") == 0) return BTN_FUEL_L2;  // FIXED: underscore
    if (strcmp(name, "FUEL_CTR1") == 0) return BTN_FUEL_CTR1;  // FIXED: underscore
    if (strcmp(name, "FUEL_CTR2") == 0) return BTN_FUEL_CTR2;  // FIXED: underscore
    if (strcmp(name, "FUEL_R1") == 0) return BTN_FUEL_R1;  // FIXED: underscore
    if (strcmp(name, "FUEL_R2") == 0) return BTN_FUEL_R2;  // FIXED: underscore
    if (strcmp(name, "APU_MST") == 0) return BTN_APU_MST;  // FIXED: underscore
    if (strcmp(name, "APU_STRT") == 0) return BTN_APU_STRT;  // FIXED: underscore
    if (strcmp(name, "APU_BLEED") == 0) return BTN_APU_BLEED;  // FIXED: underscore
    if (strcmp(name, "PACK1") == 0) return BTN_PACK1;
    if (strcmp(name, "PACK2") == 0) return BTN_PACK2;
    if (strcmp(name, "WING_ICE") == 0) return BTN_WING_ICE;  // FIXED: underscore
    if (strcmp(name, "ENG1_ICE") == 0) return BTN_ENG1_ICE;  // FIXED: underscore
    if (strcmp(name, "ENG2_ICE") == 0) return BTN_ENG2_ICE;  // FIXED: underscore
    return BTN_COUNT;  // Invalid
}

// ==================== SERIAL COMMUNICATION WITH DEBUG ====================
void handle_serial_data() {
    while (Serial.available()) {
        char c = Serial.read();
        
        if (c == '\n') {
            if (serial_index > 0) {
                serial_buffer[serial_index] = '\0';
                
                // DEBUG: Show complete message
                Serial.printf("[JSON RX] %s\n", serial_buffer);
                
                StaticJsonDocument<2048> doc;  // INCREASED SIZE
                DeserializationError error = deserializeJson(doc, serial_buffer);
                
                if (!error) {
                    const char* msg_type = doc["type"];
                    
                    if (msg_type && strcmp(msg_type, "STATE_UPDATE") == 0) {
                        JsonArray updates = doc["updates"].as<JsonArray>();
                        Serial.printf("[UPDATE] Received %d button updates\n", updates.size());
                        
                        int processed = 0;
                        for (JsonObject update : updates) {
                            const char* btn_name = update["id"];
                            uint8_t top_color = update["top_color"];
                            uint8_t bot_color = update["bot_color"];
                            
                            Serial.printf("  [%d] %s: TOP=%d BOT=%d\n",
                                         processed, btn_name, top_color, bot_color);
                            
                            overhead_btn_id_t btn_id = map_button_name(btn_name);
                            if (btn_id != BTN_COUNT) {
                                a320_overhead_update_button(btn_id,
                                                            (text_color_t)top_color,
                                                            (text_color_t)bot_color);
                                processed++;
                            } else {
                                Serial.printf("  [WARN] Unknown button: %s\n", btn_name);
                            }
                        }
                        Serial.printf("[UPDATE] Processed %d/%d buttons\n",
                                     processed, updates.size());
                        Serial.println("[status]OK");
                    }
                } else {
                    Serial.printf("[ERROR] JSON parse failed: %s\n", error.c_str());
                    Serial.printf("[ERROR] Buffer content: %s\n", serial_buffer);
                }
                
                serial_index = 0;
            }
        } else if (serial_index < SERIAL_BUFFER_SIZE - 1) {
            serial_buffer[serial_index++] = c;
        } else {
            serial_index = 0;
            Serial.println("[ERROR] Buffer overflow!");
        }
        
        last_serial_time = millis();
    }
}

// ==================== OVERHEAD BUTTON CALLBACK ====================
void on_overhead_button_press(overhead_btn_id_t btn_id) {
    Serial.printf("[BTN] Button %d pressed\n", btn_id);
}

// ==================== HEARTBEAT ====================
void send_heartbeat() {
    static unsigned long last_heartbeat = 0;
    if (millis() - last_heartbeat >= 5000) {
        StaticJsonDocument<64> doc;
        doc["type"] = "HEARTBEAT";
        doc["uptime"] = millis() / 1000;
        serializeJson(doc, Serial);
        Serial.println();
        last_heartbeat = millis();
    }
}

// ==================== SETUP ====================
void setup() {
    Serial.begin(115200);
    delay(1000);  // Wait for serial
    
    Serial.println("");
    Serial.println("============================================");
    Serial.println("  ESP32-S3 Flight Sim HMI v3.0");
    Serial.println("  Button Name Mapping FIXED");
    Serial.println("============================================");
    Serial.println("");
    
    // Backlight
    pinMode(19, OUTPUT);
    Wire.begin(15, 16);
    delay(50);
    ioex.attach(Wire);
    ioex.setDeviceAddress(0x18);
    ioex.config(1, TCA9534::Config::OUT);
    ioex.config(2, TCA9534::Config::OUT);
    Serial.println("[BOOT] Turning on backlight...");
    ioex.output(1, TCA9534::Level::H);
    delay(20);
    ioex.output(2, TCA9534::Level::H);
    delay(100);
    pinMode(1, INPUT);
    
    // Display
    Serial.println("[BOOT] Initializing display...");
    gfx.init();
    gfx.initDMA();
    gfx.startWrite();
    gfx.fillScreen(TFT_BLACK);
    
    // LVGL
    Serial.println("[BOOT] Initializing LVGL...");
    lv_init();
    size_t buffer_size = sizeof(lv_color_t) * (LCD_H_RES * LCD_V_RES / 4);
    buf = (lv_color_t *)heap_caps_malloc(buffer_size, MALLOC_CAP_SPIRAM);
    buf1 = (lv_color_t *)heap_caps_malloc(buffer_size, MALLOC_CAP_SPIRAM);
    
    if (!buf || !buf1) {
        Serial.println("[ERROR] Failed to allocate display buffers!");
        while (1);
    }
    
    lv_disp_draw_buf_init(&draw_buf, buf, buf1, LCD_H_RES * LCD_V_RES / 4);
    
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = LCD_H_RES;
    disp_drv.ver_res = LCD_V_RES;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
    
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register(&indev_drv);
    
    delay(100);
    gfx.fillScreen(TFT_BLACK);
    
    // UI
    Serial.println("[BOOT] Initializing UI...");
    ui_init();
    a320_overhead_set_button_callback(on_overhead_button_press);
    
    Serial.println("");
    Serial.println("[BOOT] ✓ Setup complete!");
    Serial.println("[BOOT] Waiting for Python bridge...");
    Serial.println("");
    Serial.println("[status]READY");
}

// ==================== MAIN LOOP ====================
void loop() {
    lv_timer_handler();
    handle_serial_data();
    send_heartbeat();
    delay(5);
}
