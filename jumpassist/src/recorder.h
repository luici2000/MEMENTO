#ifndef RECORDER_H
#define RECORDER_H

#include <Arduino.h>

bool recorder_start();
void recorder_stop();
bool recorder_is_active();
void recorder_save_frame();
void recorder_save_imu(float ax, float ay, float az);
uint32_t recorder_get_duration_ms();
uint32_t recorder_get_frame_count();
const char* recorder_get_session_path();

#endif
