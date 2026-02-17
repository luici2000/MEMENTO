#include "display.h"
#include "config.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include "esp_jpg_decode.h"

static Adafruit_ST7789* tft = NULL;
static SPIClass* spi = NULL;

// JPEG decode callback for preview
typedef struct {
    Adafruit_ST7789* tft;
    int x_offset;
    int y_offset;
    int max_width;
    int max_height;
} jpg_decode_ctx_t;

static bool jpg_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* data) {
    // This is called by the JPEG decoder to output pixel blocks
    // For now, we'll use a simpler approach
    return true;
}

bool display_init() {
    // Initialize SPI
    spi = new SPIClass(HSPI);
    spi->begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);

    // Initialize display
    tft = new Adafruit_ST7789(spi, TFT_CS, TFT_DC, TFT_RST);
    tft->init(TFT_WIDTH, TFT_HEIGHT);
    tft->setRotation(0);
    tft->fillScreen(ST77XX_BLACK);

    // Turn on backlight
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    Serial.println("[TFT] Initialized OK");
    return true;
}

void display_show_splash() {
    tft->fillScreen(ST77XX_BLACK);

    // Logo / Title
    tft->setTextSize(2);
    tft->setTextColor(ST77XX_WHITE);
    tft->setCursor(40, 80);
    tft->println("JumpAssist");

    tft->setTextSize(1);
    tft->setTextColor(ST77XX_CYAN);
    tft->setCursor(45, 110);
    tft->println("Pferdesprung-Analyse");

    tft->setTextColor(ST77XX_YELLOW);
    tft->setCursor(75, 140);
    tft->print("v");
    tft->println(JUMPASSIST_VERSION);

    // Loading bar frame
    tft->drawRect(40, 180, 160, 20, ST77XX_WHITE);
}

void display_status(const char* msg) {
    // Update loading bar
    static int progress = 0;
    progress += 20;
    if (progress > 156) progress = 156;

    tft->fillRect(42, 182, progress, 16, ST77XX_GREEN);

    // Status text
    tft->fillRect(0, 210, 240, 20, ST77XX_BLACK);
    tft->setTextSize(1);
    tft->setTextColor(ST77XX_WHITE);
    tft->setCursor(10, 215);
    tft->println(msg);
}

void display_error(const char* msg) {
    tft->fillScreen(ST77XX_RED);
    tft->setTextSize(2);
    tft->setTextColor(ST77XX_WHITE);
    tft->setCursor(70, 100);
    tft->println("ERROR");
    tft->setTextSize(1);
    tft->setCursor(10, 140);
    tft->println(msg);
}

void display_preview(uint8_t* jpg_buf, size_t jpg_len) {
    // For preview, we'll decode JPEG and scale down to 240x240
    // This is a simplified version - full implementation would use
    // hardware JPEG decoder with scaling

    // For now, show a placeholder with frame info
    static uint32_t frame_count = 0;
    frame_count++;

    if (frame_count % 10 == 0) {  // Update every 10 frames to reduce flicker
        tft->fillRect(0, 220, 240, 20, ST77XX_BLACK);
        tft->setTextSize(1);
        tft->setTextColor(ST77XX_GREEN);
        tft->setCursor(5, 225);
        tft->printf("Preview: %d KB | %d fps", jpg_len / 1024, 30);
    }
}

void display_recording_overlay(uint32_t duration_ms) {
    // Red recording indicator
    static bool blink = false;
    blink = !blink;

    if (blink) {
        tft->fillCircle(20, 20, 8, ST77XX_RED);
    } else {
        tft->fillCircle(20, 20, 8, ST77XX_BLACK);
        tft->drawCircle(20, 20, 8, ST77XX_RED);
    }

    // Duration
    uint32_t secs = duration_ms / 1000;
    uint32_t mins = secs / 60;
    secs = secs % 60;

    tft->fillRect(35, 12, 80, 20, ST77XX_BLACK);
    tft->setTextSize(2);
    tft->setTextColor(ST77XX_WHITE);
    tft->setCursor(35, 12);
    tft->printf("%02d:%02d", mins, secs);
}

void display_menu(int selected) {
    const char* items[] = {"Aufnahme", "Wiedergabe", "Einstellungen", "WiFi Sync"};
    const int item_count = 4;

    tft->fillScreen(ST77XX_BLACK);

    // Title
    tft->setTextSize(2);
    tft->setTextColor(ST77XX_CYAN);
    tft->setCursor(70, 10);
    tft->println("MENU");

    // Menu items
    for (int i = 0; i < item_count; i++) {
        int y = 60 + i * 40;

        if (i == selected) {
            tft->fillRoundRect(20, y - 5, 200, 30, 5, ST77XX_BLUE);
            tft->setTextColor(ST77XX_WHITE);
        } else {
            tft->drawRoundRect(20, y - 5, 200, 30, 5, ST77XX_WHITE);
            tft->setTextColor(ST77XX_WHITE);
        }

        tft->setTextSize(2);
        tft->setCursor(30, y);
        tft->println(items[i]);
    }

    // Footer
    tft->setTextSize(1);
    tft->setTextColor(ST77XX_YELLOW);
    tft->setCursor(10, 225);
    tft->println("OK=Select  Shutter=Back");
}

void display_config() {
    tft->fillScreen(ST77XX_BLACK);

    tft->setTextSize(2);
    tft->setTextColor(ST77XX_CYAN);
    tft->setCursor(30, 10);
    tft->println("Einstellungen");

    tft->setTextSize(1);
    tft->setTextColor(ST77XX_WHITE);

    tft->setCursor(10, 50);
    tft->println("Aufloesung: 720p");
    tft->setCursor(10, 70);
    tft->println("FPS: 30");
    tft->setCursor(10, 90);
    tft->println("IMU Rate: 100 Hz");
    tft->setCursor(10, 110);
    tft->println("Audio: 16 kHz");

    tft->setCursor(10, 150);
    tft->setTextColor(ST77XX_GREEN);
    tft->printf("SD Frei: %.1f GB", 0.0);  // TODO: actual value
}

void display_brightness(uint8_t level) {
    // PWM for backlight (0-255)
    analogWrite(TFT_BL, level);
}

void display_clear() {
    tft->fillScreen(ST77XX_BLACK);
}
