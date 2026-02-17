#ifndef STORAGE_H
#define STORAGE_H

#include <Arduino.h>

bool storage_init();
bool storage_create_session(char* session_path, size_t max_len);
bool storage_write_frame(const char* session_path, uint8_t* data, size_t len, uint32_t frame_num);
bool storage_write_imu(const char* session_path, const char* csv_line);
bool storage_write_meta(const char* session_path, const char* json);
uint64_t storage_get_free_space();
bool storage_list_sessions(char* buffer, size_t max_len);
bool storage_delete_session(const char* session_path);

#endif
