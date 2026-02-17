#include "imu.h"
#include "config.h"
#include "recorder.h"
#include <Adafruit_LIS3DH.h>
#include <Wire.h>

static Adafruit_LIS3DH lis = Adafruit_LIS3DH();
static bool imu_ready = false;

// Calibration offsets
static float offset_x = 0.0;
static float offset_y = 0.0;
static float offset_z = 0.0;

bool imu_init() {
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(I2C_FREQ);

    if (!lis.begin(LIS3DH_ADDR)) {
        Serial.println("[IMU] LIS3DH not found!");
        return false;
    }

    // Configure for high-speed sampling
    lis.setRange(LIS3DH_RANGE_16_G);  // High range for jumps
    lis.setDataRate(LIS3DH_DATARATE_100_HZ);

    imu_ready = true;
    Serial.println("[IMU] LIS3DH initialized OK");
    Serial.printf("[IMU] Range: +/- 16G, Rate: 100 Hz\n");

    return true;
}

bool imu_read(ImuData* data) {
    if (!imu_ready || !data) return false;

    lis.read();
    sensors_event_t event;
    lis.getEvent(&event);

    data->timestamp_ms = millis();
    data->acc_x = event.acceleration.x - offset_x;
    data->acc_y = event.acceleration.y - offset_y;
    data->acc_z = event.acceleration.z - offset_z;

    return true;
}

void imu_read_and_log() {
    if (!imu_ready) return;

    ImuData data;
    if (imu_read(&data)) {
        recorder_save_imu(data.acc_x, data.acc_y, data.acc_z);
    }
}

void imu_calibrate() {
    if (!imu_ready) return;

    Serial.println("[IMU] Calibrating... keep device still");

    float sum_x = 0, sum_y = 0, sum_z = 0;
    const int samples = 100;

    for (int i = 0; i < samples; i++) {
        lis.read();
        sensors_event_t event;
        lis.getEvent(&event);

        sum_x += event.acceleration.x;
        sum_y += event.acceleration.y;
        sum_z += event.acceleration.z;

        delay(10);
    }

    // Calculate offsets (assuming Z should be ~9.8 for gravity)
    offset_x = sum_x / samples;
    offset_y = sum_y / samples;
    offset_z = (sum_z / samples) - 9.81;  // Keep gravity

    Serial.printf("[IMU] Calibration done. Offsets: X=%.2f Y=%.2f Z=%.2f\n",
                  offset_x, offset_y, offset_z);
}
