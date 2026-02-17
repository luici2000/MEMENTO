#include "storage.h"
#include "config.h"
#include <SD.h>
#include <SPI.h>
#include <time.h>

static bool sd_ready = false;
static SPIClass* sd_spi = NULL;

bool storage_init() {
    // Use same SPI as display but different CS
    sd_spi = new SPIClass(HSPI);
    sd_spi->begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

    if (!SD.begin(SD_CS, *sd_spi, 40000000)) {  // 40 MHz
        Serial.println("[SD] Mount failed!");
        return false;
    }

    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("[SD] No card inserted!");
        return false;
    }

    Serial.printf("[SD] Card type: %s\n",
        cardType == CARD_MMC ? "MMC" :
        cardType == CARD_SD ? "SD" :
        cardType == CARD_SDHC ? "SDHC" : "Unknown");

    uint64_t cardSize = SD.cardSize() / (1024 * 1024);
    Serial.printf("[SD] Card size: %llu MB\n", cardSize);

    // Create sessions directory if not exists
    if (!SD.exists(SESSION_PATH)) {
        SD.mkdir(SESSION_PATH);
    }

    sd_ready = true;
    return true;
}

bool storage_create_session(char* session_path, size_t max_len) {
    if (!sd_ready) return false;

    // Create timestamp-based folder name
    struct tm timeinfo;
    time_t now = time(nullptr);
    localtime_r(&now, &timeinfo);

    // If no RTC, use millis-based name
    if (timeinfo.tm_year < 100) {
        snprintf(session_path, max_len, "%s/session_%lu",
                 SESSION_PATH, millis());
    } else {
        snprintf(session_path, max_len, "%s/%04d-%02d-%02d_%02d-%02d-%02d",
                 SESSION_PATH,
                 timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                 timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    }

    if (!SD.mkdir(session_path)) {
        Serial.printf("[SD] Failed to create session dir: %s\n", session_path);
        return false;
    }

    Serial.printf("[SD] Created session: %s\n", session_path);
    return true;
}

bool storage_write_frame(const char* session_path, uint8_t* data, size_t len, uint32_t frame_num) {
    if (!sd_ready) return false;

    char filename[128];
    snprintf(filename, sizeof(filename), "%s/frame_%06d.jpg", session_path, frame_num);

    File file = SD.open(filename, FILE_WRITE);
    if (!file) {
        Serial.printf("[SD] Failed to write frame: %s\n", filename);
        return false;
    }

    size_t written = file.write(data, len);
    file.close();

    return (written == len);
}

bool storage_write_imu(const char* session_path, const char* csv_line) {
    if (!sd_ready) return false;

    char filename[128];
    snprintf(filename, sizeof(filename), "%s/imu.csv", session_path);

    File file = SD.open(filename, FILE_APPEND);
    if (!file) {
        // Try creating with header
        file = SD.open(filename, FILE_WRITE);
        if (!file) return false;
        file.println("timestamp_ms,acc_x,acc_y,acc_z");
    }

    file.println(csv_line);
    file.close();
    return true;
}

bool storage_write_meta(const char* session_path, const char* json) {
    if (!sd_ready) return false;

    char filename[128];
    snprintf(filename, sizeof(filename), "%s/meta.json", session_path);

    File file = SD.open(filename, FILE_WRITE);
    if (!file) return false;

    file.print(json);
    file.close();
    return true;
}

uint64_t storage_get_free_space() {
    if (!sd_ready) return 0;
    return SD.totalBytes() - SD.usedBytes();
}

bool storage_list_sessions(char* buffer, size_t max_len) {
    if (!sd_ready) return false;

    File root = SD.open(SESSION_PATH);
    if (!root || !root.isDirectory()) return false;

    buffer[0] = '\0';
    size_t pos = 0;

    File entry;
    while ((entry = root.openNextFile()) && pos < max_len - 50) {
        if (entry.isDirectory()) {
            pos += snprintf(buffer + pos, max_len - pos, "%s\n", entry.name());
        }
        entry.close();
    }
    root.close();

    return true;
}

bool storage_delete_session(const char* session_path) {
    if (!sd_ready) return false;

    File dir = SD.open(session_path);
    if (!dir || !dir.isDirectory()) return false;

    // Delete all files in directory
    File entry;
    while ((entry = dir.openNextFile())) {
        char filepath[128];
        snprintf(filepath, sizeof(filepath), "%s/%s", session_path, entry.name());
        entry.close();
        SD.remove(filepath);
    }
    dir.close();

    // Remove directory
    return SD.rmdir(session_path);
}
