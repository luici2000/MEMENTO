/**
 * JumpAssist v1.0
 * Pferdesprung-Analyse System für Adafruit MEMENTO
 *
 * Features:
 * - 720p @ 30 FPS Video Recording
 * - Accelerometer Datenaufzeichnung (100 Hz)
 * - Audio Recording (16 kHz)
 * - WiFi Download & SD-Karte
 * - Touch-UI für Steuerung
 */

#include <Arduino.h>
#include "config.h"
#include "camera.h"
#include "display.h"
#include "imu.h"
#include "audio.h"
#include "storage.h"
#include "ui.h"
#include "webserver.h"
#include "recorder.h"

// ============================================
// Global State
// ============================================
#define STATE_INIT      0
#define STATE_PREVIEW   1
#define STATE_MENU      2
#define STATE_RECORDING 3
#define STATE_PLAYBACK  4
#define STATE_CONFIG    5
#define STATE_WIFI_SYNC 6
#define STATE_ERROR     7

volatile int currentState = STATE_INIT;
volatile bool shutterPressed = false;

// Task Handles
TaskHandle_t cameraTaskHandle = NULL;
TaskHandle_t imuTaskHandle = NULL;
TaskHandle_t audioTaskHandle = NULL;
TaskHandle_t uiTaskHandle = NULL;

// ============================================
// ISR - Shutter Button
// ============================================
void IRAM_ATTR onShutterPress() {
    shutterPressed = true;
}

// ============================================
// FreeRTOS Tasks
// ============================================

// Camera Task - Core 1 (Performance Critical)
void cameraTask(void *pvParameters) {
    while (true) {
        if (currentState == STATE_PREVIEW || currentState == STATE_RECORDING) {
            camera_capture_frame();

            if (currentState == STATE_RECORDING) {
                recorder_save_frame();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000 / CAM_TARGET_FPS));
    }
}

// IMU Task - Core 0
void imuTask(void *pvParameters) {
    TickType_t lastWakeTime = xTaskGetTickCount();
    const TickType_t frequency = pdMS_TO_TICKS(1000 / IMU_SAMPLE_RATE_HZ);

    while (true) {
        if (currentState == STATE_RECORDING) {
            imu_read_and_log();
        }
        vTaskDelayUntil(&lastWakeTime, frequency);
    }
}

// Audio Task - Core 0
void audioTask(void *pvParameters) {
    while (true) {
        if (currentState == STATE_RECORDING) {
            audio_record_chunk();
        }
        vTaskDelay(pdMS_TO_TICKS(10));  // ~100 Hz check
    }
}

// UI Task - Core 0
void uiTask(void *pvParameters) {
    while (true) {
        ui_handle_buttons();
        ui_update_display();

        // Handle shutter button
        if (shutterPressed) {
            shutterPressed = false;
            ui_toggle_recording();
        }

        vTaskDelay(pdMS_TO_TICKS(50));  // 20 Hz UI update
    }
}

// ============================================
// Setup
// ============================================
void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("================================");
    Serial.println("JumpAssist v" JUMPASSIST_VERSION);
    Serial.println("Pferdesprung-Analyse System");
    Serial.println("================================");

    // Initialize Display first (for status messages)
    Serial.println("[INIT] Display...");
    if (!display_init()) {
        Serial.println("[ERROR] Display init failed!");
        currentState = STATE_ERROR;
        return;
    }
    display_show_splash();

    // Initialize Storage
    Serial.println("[INIT] SD Card...");
    display_status("SD Card...");
    if (!storage_init()) {
        Serial.println("[ERROR] SD Card init failed!");
        display_error("SD Card Error!");
        currentState = STATE_ERROR;
        return;
    }

    // Initialize Camera
    Serial.println("[INIT] Camera...");
    display_status("Camera...");
    if (!camera_init()) {
        Serial.println("[ERROR] Camera init failed!");
        display_error("Camera Error!");
        currentState = STATE_ERROR;
        return;
    }

    // Initialize IMU
    Serial.println("[INIT] IMU...");
    display_status("IMU...");
    if (!imu_init()) {
        Serial.println("[ERROR] IMU init failed!");
        display_error("IMU Error!");
        currentState = STATE_ERROR;
        return;
    }

    // Initialize Audio
    Serial.println("[INIT] Audio...");
    display_status("Audio...");
    if (!audio_init()) {
        Serial.println("[WARN] Audio init failed - continuing without audio");
    }

    // Initialize Buttons
    Serial.println("[INIT] Buttons...");
    display_status("Buttons...");
    if (!ui_init()) {
        Serial.println("[ERROR] UI init failed!");
        display_error("Button Error!");
        currentState = STATE_ERROR;
        return;
    }

    // Shutter Button ISR
    pinMode(BTN_SHUTTER, INPUT_PULLUP);
    attachInterrupt(BTN_SHUTTER, onShutterPress, FALLING);

    // Initialize WiFi (AP Mode)
    Serial.println("[INIT] WiFi...");
    display_status("WiFi...");
    webserver_init();

    // Create FreeRTOS Tasks
    Serial.println("[INIT] Starting tasks...");
    display_status("Starting...");

    xTaskCreatePinnedToCore(
        cameraTask,
        "Camera",
        8192,
        NULL,
        2,  // High priority
        &cameraTaskHandle,
        1   // Core 1
    );

    xTaskCreatePinnedToCore(
        imuTask,
        "IMU",
        4096,
        NULL,
        1,
        &imuTaskHandle,
        0   // Core 0
    );

    xTaskCreatePinnedToCore(
        audioTask,
        "Audio",
        4096,
        NULL,
        1,
        &audioTaskHandle,
        0   // Core 0
    );

    xTaskCreatePinnedToCore(
        uiTask,
        "UI",
        4096,
        NULL,
        1,
        &uiTaskHandle,
        0   // Core 0
    );

    // Ready!
    Serial.println("[INIT] Complete!");
    Serial.println("================================");
    display_status("Ready!");
    delay(500);

    currentState = STATE_PREVIEW;
}

// ============================================
// Loop (minimal - tasks handle everything)
// ============================================
void loop() {
    // Main loop just monitors system health
    static unsigned long lastHealthCheck = 0;

    if (millis() - lastHealthCheck > 5000) {
        lastHealthCheck = millis();

        // Log memory stats
        Serial.printf("[HEALTH] Free heap: %d, PSRAM: %d\n",
            ESP.getFreeHeap(),
            ESP.getFreePsram());
    }

    vTaskDelay(pdMS_TO_TICKS(100));
}
