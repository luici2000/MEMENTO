# JumpAssist v1.0

Pferdesprung-Analyse System für Adafruit MEMENTO

## Features

- **Video Recording**: 720p @ 30 FPS (MJPEG)
- **IMU Daten**: 100 Hz Accelerometer (LIS3DH)
- **Audio**: 16 kHz MEMS Mikrofon
- **WiFi Download**: Web-Interface zum Datentransfer
- **SD-Karte**: Lokale Speicherung

## Hardware

- Adafruit MEMENTO Camera Board
- microSD-Karte (mind. 8 GB empfohlen)
- Optional: LiPo-Akku (420mAh empfohlen)

## Installation

### PlatformIO (empfohlen)

```bash
cd jumpassist
pio run --target upload
pio device monitor
```

### Arduino IDE

1. ESP32 Board-Paket installieren
2. Libraries installieren (siehe platformio.ini)
3. Board: "Adafruit Feather ESP32-S3"
4. Upload

## Bedienung

### Buttons

| Button | Funktion |
|--------|----------|
| Shutter (oben) | Aufnahme starten/stoppen |
| Select | Menü öffnen / Zurück |
| OK | Auswählen |
| Up/Down | Navigation |

### Display-Zustände

1. **Preview**: Live-Kamerabild
2. **Menu**: Hauptmenü
3. **Recording**: Aufnahme läuft (rotes Blinken)
4. **Config**: Einstellungen

### WiFi-Transfer

1. Mit WLAN "JumpAssist" verbinden (Passwort: jump1234)
2. Im Browser: http://192.168.4.1
3. Sessions durchsuchen und downloaden

## Datenformat

```
/sessions/
  /2024-03-15_14-30-00/
    frame_000000.jpg    # Video-Frames
    frame_000001.jpg
    ...
    imu.csv             # Accelerometer-Daten
    audio.wav           # Audio
    meta.json           # Session-Metadaten
```

### imu.csv Format

```csv
timestamp_ms,acc_x,acc_y,acc_z
0,0.12,-0.05,9.81
10,0.15,-0.03,9.79
...
```

### meta.json Format

```json
{
  "version": "1.0.0",
  "start_time": 12345678,
  "end_time": 12567890,
  "duration_ms": 222212,
  "video_fps": 30,
  "video_resolution": "1280x720",
  "video_frames": 6666,
  "actual_fps": 29.8,
  "imu_rate_hz": 100,
  "audio_rate_hz": 16000
}
```

## Synchronisation

Alle Timestamps sind in Millisekunden seit Session-Start. Für GPS/UWB-Sync:

1. Externes Sync-Signal an A0 (GPIO17) anschließen
2. Signal-Flanke als Referenzpunkt nutzen
3. GPS/UWB-Timestamps entsprechend offsetten

## Zukünftige Erweiterungen

- [ ] BNO085 IMU Integration (9-DOF)
- [ ] GPS/RTK-GPS Modul
- [ ] UWB Ortung
- [ ] Echtzeit-Analyse auf Device
- [ ] Bluetooth-Steuerung

## Troubleshooting

### Kamera startet nicht
- Schutzfolie von der Linse entfernt?
- PSRAM aktiviert in Board-Settings?

### SD-Karte nicht erkannt
- FAT32 formatiert?
- Karte richtig eingesteckt?

### Niedriger FPS
- SD-Karte zu langsam (Class 10 empfohlen)
- JPEG-Qualität erhöhen (höhere Zahl = kleinere Files)
