#ifndef AUDIO_H
#define AUDIO_H

#include <Arduino.h>

bool audio_init();
void audio_record_chunk();
void audio_start_recording(const char* filename);
void audio_stop_recording();
bool audio_is_recording();

#endif
