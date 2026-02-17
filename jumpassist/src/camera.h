#ifndef CAMERA_H
#define CAMERA_H

#include <Arduino.h>
#include "esp_camera.h"

bool camera_init();
bool camera_capture_frame();
camera_fb_t* camera_get_frame();
void camera_return_frame(camera_fb_t* fb);
void camera_set_resolution(framesize_t size);
void camera_set_quality(int quality);

#endif
