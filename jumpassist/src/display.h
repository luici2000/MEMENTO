#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>

bool display_init();
void display_show_splash();
void display_status(const char* msg);
void display_error(const char* msg);
void display_preview(uint8_t* jpg_buf, size_t jpg_len);
void display_recording_overlay(uint32_t duration_ms);
void display_menu(int selected);
void display_config();
void display_brightness(uint8_t level);
void display_clear();

#endif
