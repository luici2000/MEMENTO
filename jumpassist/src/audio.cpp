#include "audio.h"
#include "config.h"
#include <driver/i2s.h>
#include <FS.h>
#include <SD.h>

static bool audio_ready = false;
static bool recording = false;
static File audio_file;

// Audio buffer
#define AUDIO_BUFFER_SIZE 1024
static int16_t audio_buffer[AUDIO_BUFFER_SIZE];

// WAV header structure
struct WavHeader {
    char riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t file_size;
    char wave[4] = {'W', 'A', 'V', 'E'};
    char fmt[4] = {'f', 'm', 't', ' '};
    uint32_t fmt_size = 16;
    uint16_t audio_format = 1;  // PCM
    uint16_t num_channels = 1;  // Mono
    uint32_t sample_rate = AUDIO_SAMPLE_RATE;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    uint32_t data_size;
};

bool audio_init() {
    // Configure I2S for analog microphone input
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_ADC_BUILT_IN),
        .sample_rate = AUDIO_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = AUDIO_BUFFER_SIZE,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };

    esp_err_t err = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("[AUDIO] I2S install failed: %d\n", err);
        return false;
    }

    // Configure ADC for microphone pin
    err = i2s_set_adc_mode(ADC_UNIT_1, ADC1_CHANNEL_1);  // GPIO2
    if (err != ESP_OK) {
        Serial.printf("[AUDIO] ADC mode failed: %d\n", err);
        return false;
    }

    audio_ready = true;
    Serial.println("[AUDIO] Initialized OK");
    return true;
}

void audio_start_recording(const char* filename) {
    if (!audio_ready || recording) return;

    audio_file = SD.open(filename, FILE_WRITE);
    if (!audio_file) {
        Serial.printf("[AUDIO] Failed to create file: %s\n", filename);
        return;
    }

    // Write placeholder WAV header (will update at end)
    WavHeader header;
    header.byte_rate = AUDIO_SAMPLE_RATE * 1 * 16 / 8;
    header.block_align = 1 * 16 / 8;
    header.file_size = 0;  // Placeholder
    header.data_size = 0;  // Placeholder

    audio_file.write((uint8_t*)&header, sizeof(header));

    // Enable ADC
    i2s_adc_enable(I2S_NUM_0);

    recording = true;
    Serial.printf("[AUDIO] Recording started: %s\n", filename);
}

void audio_record_chunk() {
    if (!recording) return;

    size_t bytes_read = 0;
    esp_err_t err = i2s_read(I2S_NUM_0, audio_buffer, sizeof(audio_buffer),
                             &bytes_read, pdMS_TO_TICKS(100));

    if (err == ESP_OK && bytes_read > 0) {
        // Process samples (remove DC offset, scale)
        for (int i = 0; i < bytes_read / 2; i++) {
            // ADC values are 12-bit, scale to 16-bit
            audio_buffer[i] = (audio_buffer[i] - 2048) << 4;
        }

        audio_file.write((uint8_t*)audio_buffer, bytes_read);
    }
}

void audio_stop_recording() {
    if (!recording) return;

    i2s_adc_disable(I2S_NUM_0);
    recording = false;

    // Update WAV header with actual sizes
    uint32_t file_size = audio_file.size();
    uint32_t data_size = file_size - 44;  // Header is 44 bytes

    // Seek to file_size position (offset 4)
    audio_file.seek(4);
    uint32_t riff_size = file_size - 8;
    audio_file.write((uint8_t*)&riff_size, 4);

    // Seek to data_size position (offset 40)
    audio_file.seek(40);
    audio_file.write((uint8_t*)&data_size, 4);

    audio_file.close();
    Serial.printf("[AUDIO] Recording stopped. Size: %d bytes\n", file_size);
}

bool audio_is_recording() {
    return recording;
}
