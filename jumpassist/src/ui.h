#ifndef UI_H
#define UI_H

#include <Arduino.h>

enum MenuItem {
    MENU_RECORD,
    MENU_PLAYBACK,
    MENU_CONFIG,
    MENU_WIFI,
    MENU_COUNT
};

bool ui_init();
void ui_handle_buttons();
void ui_update_display();
void ui_toggle_recording();
void ui_show_menu();
void ui_show_config();
MenuItem ui_get_selected();

#endif
