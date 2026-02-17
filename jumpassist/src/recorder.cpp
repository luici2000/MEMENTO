#include "recorder.h"
#include "config.h"
#include "storage.h"
#include "camera.h"
#include "audio.h"
#include <ArduinoJson.h>
#include <SD.h>

static bool active = false;
static char session_path[128];
static uint32_t start_time = 0;
static uint32_t frame_count = 0;

// IMU file handle for faster writes
static File imu_file;

bool recorder_start() {
    // Create new session folder
    if (!storage_create_session(session_path, sizeof(session_path))) {
        Serial.println("[REC] Failed to create session");
        return false;
    }

    // Create IMU file with header
    char imu_path[160];
    snprintf(imu_path, sizeof(imu_path), "%s/imu.csv", session_path);
    imu_file = SD.open(imu_path, FILE_WRITE);
    if (imu_file) {
        imu_file.println("timestamp_ms,acc_x,acc_y,acc_z");
    }

    // Start audio recording
    char audio_path[160];
    snprintf(audio_path, sizeof(audio_path), "%s/audio.wav", session_path);
    audio_start_recording(audio_path);

    // Create metadata
    JsonDocument doc;
    doc["version"] = JUMPASSIST_VERSION;
    doc["start_time"] = millis();
    doc["video_fps"] = CAM_TARGET_FPS;
    doc["video_resolution"] = "1280x720";
    doc["imu_rate_hz"] = IMU_SAMPLE_RATE_HZ;
    doc["audio_rate_hz"] = AUDIO_SAMPLE_RATE;

    char meta_json[512];
    serializeJsonPretty(doc, meta_json, sizeof(meta_json));
    storage_write_meta(session_path, meta_json);

    start_time = millis();
    frame_count = 0;
    active = true;

    Serial.printf("[REC] Started: %s\n", session_path);
    return true;
}

void recorder_stop() {
    if (!active) return;

    active = false;

    // Close IMU file
    if (imu_file) {
        imu_file.close();
    }

    // Stop audio
    audio_stop_recording();

    // Update metadata with end time and stats
    uint32_t duration = millis() - start_time;

    JsonDocument doc;
    doc["version"] = JUMPASSIST_VERSION;
    doc["start_time"] = start_time;
    doc["end_time"] = millis();
    doc["duration_ms"] = duration;
    doc["video_fps"] = CAM_TARGET_FPS;
    doc["video_resolution"] = "1280x720";
    doc["video_frames"] = frame_count;
    doc["actual_fps"] = (float)frame_count / (duration / 1000.0);
    doc["imu_rate_hz"] = IMU_SAMPLE_RATE_HZ;
    doc["audio_rate_hz"] = AUDIO_SAMPLE_RATE;

    char meta_json[512];
    serializeJsonPretty(doc, meta_json, sizeof(meta_json));
    storage_write_meta(session_path, meta_json);

    Serial.printf("[REC] Stopped. Frames: %d, Duration: %d ms, FPS: %.1f\n",
                  frame_count, duration, (float)frame_count / (duration / 1000.0));
}

bool recorder_is_active() {
    return active;
}

void recorder_save_frame() {
    if (!active) return;

    camera_fb_t* fb = camera_get_frame();
    if (fb) {
        storage_write_frame(session_path, fb->buf, fb->len, frame_count);
        frame_count++;
        camera_return_frame(fb);
    }
}

void recorder_save_imu(float ax, float ay, float az) {
    if (!active || !imu_file) return;

    uint32_t timestamp = millis() - start_time;
    imu_file.printf("%lu,%.4f,%.4f,%.4f\n", timestamp, ax, ay, az);
}

uint32_t recorder_get_duration_ms() {
    if (!active) return 0;
    return millis() - start_time;
}

uint32_t recorder_get_frame_count() {
    return frame_count;
}

const char* recorder_get_session_path() {
    return session_path;
}
