#ifndef CONFIG_H
#define CONFIG_H

// ============================================
// JumpAssist Configuration
// ============================================

// ----- Version -----
#define JUMPASSIST_VERSION "1.0.0"

// ----- WiFi -----
#define WIFI_SSID "JumpAssist"
#define WIFI_PASSWORD "jump1234"
#define WIFI_AP_MODE true  // Access Point Modus

// ----- Camera (OV5640) -----
#define CAM_PIN_PWDN    21
#define CAM_PIN_RESET   47
#define CAM_PIN_XCLK    8
#define CAM_PIN_SIOD    34  // I2C SDA
#define CAM_PIN_SIOC    33  // I2C SCL
#define CAM_PIN_D7      7
#define CAM_PIN_D6      9
#define CAM_PIN_D5      10
#define CAM_PIN_D4      12
#define CAM_PIN_D3      14
#define CAM_PIN_D2      16
#define CAM_PIN_D1      15
#define CAM_PIN_D0      13
#define CAM_PIN_VSYNC   5
#define CAM_PIN_HREF    6
#define CAM_PIN_PCLK    11

// Camera Settings
#define CAM_FRAME_SIZE FRAMESIZE_HD  // 1280x720
#define CAM_JPEG_QUALITY 12          // 0-63, lower = better
#define CAM_TARGET_FPS 30

// ----- Display (ST7789) -----
#define TFT_CS    39
#define TFT_DC    40
#define TFT_RST   38
#define TFT_BL    45
#define TFT_MOSI  35
#define TFT_SCK   36
#define TFT_MISO  37
#define TFT_WIDTH  240
#define TFT_HEIGHT 240

// ----- SD Card -----
#define SD_CS     48
#define SD_MOSI   TFT_MOSI
#define SD_SCK    TFT_SCK
#define SD_MISO   TFT_MISO

// ----- I2C -----
#define I2C_SDA   34
#define I2C_SCL   33
#define I2C_FREQ  400000

// I2C Addresses
#define AW9523_ADDR   0x58
#define LIS3DH_ADDR   0x19
#define BNO085_ADDR   0x4A  // Future IMU

// ----- Audio (MEMS Mic) -----
#define MIC_PIN       2
#define SPEAKER_PIN   46
#define AUDIO_SAMPLE_RATE 16000

// ----- Buttons (via AW9523) -----
#define BTN_OK      11
#define BTN_SELECT  1
#define BTN_UP      13
#define BTN_DOWN    15
#define BTN_LEFT    14
#define BTN_RIGHT   12

// Shutter Button (direct GPIO)
#define BTN_SHUTTER 0

// ----- NeoPixel -----
#define NEOPIXEL_PIN  1
#define NEOPIXEL_NUM  1

// ----- Recording -----
#define SESSION_PATH "/sessions"
#define MAX_RECORDING_MINUTES 30
#define IMU_SAMPLE_RATE_HZ 100  // 100 Hz für Accelerometer

// ----- Sync -----
// Timestamps in Millisekunden seit Session-Start
// Format für spätere GPS/UWB Synchronisation
#define SYNC_PULSE_PIN 17  // A0 - für externes Sync-Signal

#endif // CONFIG_H
