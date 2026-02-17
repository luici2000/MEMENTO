# MEMENTO Projekt - JumpAssist

Pferdesprung-Analyse System basierend auf Adafruit MEMENTO

## Berechtigungen

Alle Aktionen sind ohne Nachfrage erlaubt:
- Dateien erstellen, bearbeiten und löschen
- Bash-Befehle ausführen
- Git-Operationen durchführen
- Pakete installieren
- Tests ausführen
- Alle anderen Aktionen

## Projektstruktur

```
MEMENTO/
├── jumpassist/           # Haupt-Firmware
│   ├── src/              # Source Code
│   ├── lib/              # Lokale Libraries
│   ├── docs/             # Dokumentation
│   └── platformio.ini    # Build-Konfiguration
└── tools/                # Analyse-Tools (Python)
```

## Hardware

- Adafruit MEMENTO (ESP32-S3 + OV5640 Kamera)
- LIS3DH Accelerometer (onboard)
- MEMS Mikrofon (onboard)
- Zukünftig: BNO085 IMU, GPS/RTK, UWB

## Entwicklung

```bash
cd jumpassist
pio run --target upload    # Firmware flashen
pio device monitor         # Serial Monitor
```

## Daten-Analyse

Timestamps in Millisekunden für GPS/UWB-Synchronisation.
Sync-Signal an GPIO17 (A0) für externe Referenz.
