#include "ui.h"
#include "config.h"
#include "display.h"
#include "recorder.h"
#include "camera.h"
#include <Adafruit_AW9523.h>
#include <Wire.h>

// System states - must match main.cpp enum
#define STATE_INIT      0
#define STATE_PREVIEW   1
#define STATE_MENU      2
#define STATE_RECORDING 3
#define STATE_PLAYBACK  4
#define STATE_CONFIG    5
#define STATE_WIFI_SYNC 6
#define STATE_ERROR     7

// External state from main.cpp
extern volatile int currentState;

static Adafruit_AW9523 aw;
static bool aw_ready = false;
static MenuItem selected_item = MENU_RECORD;

// Button debounce
static uint32_t last_button_time = 0;
#define DEBOUNCE_MS 200

// Button state
static bool btn_ok = false;
static bool btn_select = false;
static bool btn_up = false;
static bool btn_down = false;
static bool btn_left = false;
static bool btn_right = false;

bool ui_init() {
    if (!aw.begin(AW9523_ADDR)) {
        Serial.println("[UI] AW9523 not found!");
        return false;
    }

    // Configure button pins as inputs
    aw.pinMode(BTN_OK, INPUT);
    aw.pinMode(BTN_SELECT, INPUT);
    aw.pinMode(BTN_UP, INPUT);
    aw.pinMode(BTN_DOWN, INPUT);
    aw.pinMode(BTN_LEFT, INPUT);
    aw.pinMode(BTN_RIGHT, INPUT);

    aw_ready = true;
    Serial.println("[UI] AW9523 initialized OK");
    return true;
}

static void read_buttons() {
    if (!aw_ready) return;

    // Read all buttons (active low)
    btn_ok = !aw.digitalRead(BTN_OK);
    btn_select = !aw.digitalRead(BTN_SELECT);
    btn_up = !aw.digitalRead(BTN_UP);
    btn_down = !aw.digitalRead(BTN_DOWN);
    btn_left = !aw.digitalRead(BTN_LEFT);
    btn_right = !aw.digitalRead(BTN_RIGHT);
}

void ui_handle_buttons() {
    read_buttons();

    uint32_t now = millis();
    if (now - last_button_time < DEBOUNCE_MS) return;

    // Handle based on current state
    if (currentState == STATE_PREVIEW) {
        if (btn_select) {
            last_button_time = now;
            currentState = STATE_MENU;
            display_menu(selected_item);
        }
    }
    else if (currentState == STATE_MENU) {
        if (btn_up) {
            last_button_time = now;
            if (selected_item > 0) {
                selected_item = (MenuItem)(selected_item - 1);
            } else {
                selected_item = (MenuItem)(MENU_COUNT - 1);
            }
            display_menu(selected_item);
        }
        else if (btn_down) {
            last_button_time = now;
            selected_item = (MenuItem)((selected_item + 1) % MENU_COUNT);
            display_menu(selected_item);
        }
        else if (btn_ok) {
            last_button_time = now;
            if (selected_item == MENU_RECORD) {
                ui_toggle_recording();
            }
            else if (selected_item == MENU_CONFIG) {
                currentState = STATE_CONFIG;
                display_config();
            }
            else if (selected_item == MENU_WIFI) {
                currentState = STATE_WIFI_SYNC;
                // TODO: show WiFi screen
            }
        }
        else if (btn_select) {
            last_button_time = now;
            currentState = STATE_PREVIEW;
            display_clear();
        }
    }
    else if (currentState == STATE_RECORDING) {
        // During recording, only shutter stops (handled in main)
        // Select shows quick menu overlay
    }
    else if (currentState == STATE_CONFIG) {
        if (btn_select || btn_ok) {
            last_button_time = now;
            currentState = STATE_MENU;
            display_menu(selected_item);
        }
    }
}

void ui_update_display() {
    if (currentState == STATE_PREVIEW) {
        camera_fb_t* fb = camera_get_frame();
        if (fb) {
            display_preview(fb->buf, fb->len);
            camera_return_frame(fb);
        }
    }
    else if (currentState == STATE_RECORDING) {
        camera_fb_t* fb = camera_get_frame();
        if (fb) {
            display_preview(fb->buf, fb->len);
            camera_return_frame(fb);
        }
        display_recording_overlay(recorder_get_duration_ms());
    }
    // Other states handle their own display updates
}

void ui_toggle_recording() {
    if (currentState == STATE_RECORDING) {
        recorder_stop();
        currentState = STATE_PREVIEW;
        display_clear();
    } else {
        if (recorder_start()) {
            currentState = STATE_RECORDING;
        }
    }
}

void ui_show_menu() {
    currentState = STATE_MENU;
    display_menu(selected_item);
}

void ui_show_config() {
    currentState = STATE_CONFIG;
    display_config();
}

MenuItem ui_get_selected() {
    return selected_item;
}
