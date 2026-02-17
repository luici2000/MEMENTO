#ifndef IMU_H
#define IMU_H

#include <Arduino.h>

struct ImuData {
    uint32_t timestamp_ms;
    float acc_x;
    float acc_y;
    float acc_z;
};

bool imu_init();
bool imu_read(ImuData* data);
void imu_read_and_log();
void imu_calibrate();

#endif
