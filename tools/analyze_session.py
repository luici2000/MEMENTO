#!/usr/bin/env python3
"""
JumpAssist Session Analyzer
Analysiert aufgezeichnete Pferdesprung-Sessions

Features:
- IMU-Daten visualisieren
- Sprünge automatisch erkennen
- Video-Frames zu Video konvertieren
- GPS/UWB Daten synchronisieren (optional)
"""

import os
import sys
import json
import argparse
from pathlib import Path
from datetime import datetime
import csv

try:
    import numpy as np
    import matplotlib.pyplot as plt
    from scipy import signal
    HAS_SCIPY = True
except ImportError:
    HAS_SCIPY = False
    print("Hinweis: numpy/scipy/matplotlib nicht installiert.")
    print("Installieren mit: pip install numpy scipy matplotlib")


class JumpAssistAnalyzer:
    def __init__(self, session_path: str):
        self.session_path = Path(session_path)
        self.meta = None
        self.imu_data = None
        self.jumps = []

    def load_session(self):
        """Lädt alle Session-Daten"""
        # Meta laden
        meta_file = self.session_path / "meta.json"
        if meta_file.exists():
            with open(meta_file) as f:
                self.meta = json.load(f)
            print(f"Session geladen: {self.session_path.name}")
            print(f"  Dauer: {self.meta.get('duration_ms', 0) / 1000:.1f}s")
            print(f"  Frames: {self.meta.get('video_frames', 0)}")
            print(f"  FPS: {self.meta.get('actual_fps', 0):.1f}")

        # IMU Daten laden
        imu_file = self.session_path / "imu.csv"
        if imu_file.exists():
            self.imu_data = self._load_imu(imu_file)
            print(f"  IMU Samples: {len(self.imu_data['timestamp'])}")

    def _load_imu(self, filepath: Path) -> dict:
        """Lädt IMU CSV Datei"""
        data = {
            'timestamp': [],
            'acc_x': [],
            'acc_y': [],
            'acc_z': [],
            'acc_magnitude': []
        }

        with open(filepath) as f:
            reader = csv.DictReader(f)
            for row in reader:
                data['timestamp'].append(float(row['timestamp_ms']))
                ax = float(row['acc_x'])
                ay = float(row['acc_y'])
                az = float(row['acc_z'])
                data['acc_x'].append(ax)
                data['acc_y'].append(ay)
                data['acc_z'].append(az)
                # Magnitude berechnen
                data['acc_magnitude'].append(
                    (ax**2 + ay**2 + az**2) ** 0.5
                )

        return data

    def detect_jumps(self, threshold: float = 15.0, min_duration_ms: float = 200):
        """
        Erkennt Sprünge basierend auf Accelerometer-Peaks

        Args:
            threshold: Minimale G-Kraft für Sprung-Erkennung
            min_duration_ms: Minimale Zeit zwischen Sprüngen
        """
        if not self.imu_data or not HAS_SCIPY:
            print("Keine IMU-Daten oder scipy nicht verfügbar")
            return []

        timestamps = np.array(self.imu_data['timestamp'])
        magnitude = np.array(self.imu_data['acc_magnitude'])

        # Peaks finden
        # Mindestabstand in Samples (bei 100 Hz)
        min_samples = int(min_duration_ms / 10)

        peaks, properties = signal.find_peaks(
            magnitude,
            height=threshold,
            distance=min_samples,
            prominence=5.0
        )

        self.jumps = []
        for i, peak_idx in enumerate(peaks):
            jump = {
                'id': i + 1,
                'timestamp_ms': timestamps[peak_idx],
                'peak_g': magnitude[peak_idx],
                'frame_estimate': int(timestamps[peak_idx] / 1000 *
                                     self.meta.get('actual_fps', 30))
            }
            self.jumps.append(jump)

        print(f"\n{len(self.jumps)} Sprünge erkannt:")
        for j in self.jumps:
            print(f"  #{j['id']}: {j['timestamp_ms']/1000:.2f}s - "
                  f"{j['peak_g']:.1f}G (Frame ~{j['frame_estimate']})")

        return self.jumps

    def plot_imu(self, save_path: str = None):
        """Erstellt IMU-Diagramm"""
        if not self.imu_data or not HAS_SCIPY:
            print("Keine IMU-Daten oder matplotlib nicht verfügbar")
            return

        timestamps = np.array(self.imu_data['timestamp']) / 1000  # zu Sekunden

        fig, axes = plt.subplots(2, 1, figsize=(14, 8), sharex=True)

        # Plot 1: Einzelne Achsen
        ax1 = axes[0]
        ax1.plot(timestamps, self.imu_data['acc_x'], label='X', alpha=0.8)
        ax1.plot(timestamps, self.imu_data['acc_y'], label='Y', alpha=0.8)
        ax1.plot(timestamps, self.imu_data['acc_z'], label='Z', alpha=0.8)
        ax1.set_ylabel('Beschleunigung (m/s²)')
        ax1.set_title(f'JumpAssist Session: {self.session_path.name}')
        ax1.legend()
        ax1.grid(True, alpha=0.3)

        # Plot 2: Magnitude mit Sprung-Markierungen
        ax2 = axes[1]
        ax2.plot(timestamps, self.imu_data['acc_magnitude'],
                 label='Magnitude', color='purple')

        # Sprünge markieren
        for jump in self.jumps:
            t = jump['timestamp_ms'] / 1000
            ax2.axvline(x=t, color='red', linestyle='--', alpha=0.7)
            ax2.annotate(f"#{jump['id']}\n{jump['peak_g']:.1f}G",
                        (t, jump['peak_g']),
                        textcoords="offset points",
                        xytext=(5, 5),
                        fontsize=8)

        ax2.axhline(y=9.81, color='green', linestyle=':',
                    label='1G (Ruhe)', alpha=0.5)
        ax2.set_ylabel('G-Kraft (m/s²)')
        ax2.set_xlabel('Zeit (Sekunden)')
        ax2.legend()
        ax2.grid(True, alpha=0.3)

        plt.tight_layout()

        if save_path:
            plt.savefig(save_path, dpi=150)
            print(f"Plot gespeichert: {save_path}")
        else:
            plt.show()

    def sync_with_gps(self, gps_file: str, sync_offset_ms: float = 0):
        """
        Synchronisiert IMU-Daten mit GPS-Track

        Args:
            gps_file: Pfad zur GPS-Datei (GPX oder CSV)
            sync_offset_ms: Zeitversatz zwischen GPS und IMU
        """
        # TODO: Implementierung für GPS-Sync
        print("GPS-Sync noch nicht implementiert")
        print("Geplant: GPX-Import, RTK-GPS Support, UWB-Integration")

    def export_jumps(self, output_file: str = None):
        """Exportiert erkannte Sprünge als JSON"""
        if not output_file:
            output_file = self.session_path / "jumps.json"

        export_data = {
            'session': self.session_path.name,
            'analyzed_at': datetime.now().isoformat(),
            'total_jumps': len(self.jumps),
            'jumps': self.jumps
        }

        with open(output_file, 'w') as f:
            json.dump(export_data, f, indent=2)

        print(f"Sprünge exportiert: {output_file}")

    def frames_to_video(self, output_file: str = None, fps: float = None):
        """Konvertiert JPEG-Frames zu Video"""
        try:
            import cv2
        except ImportError:
            print("OpenCV nicht installiert. Installieren mit: pip install opencv-python")
            return

        if not output_file:
            output_file = str(self.session_path / "video.mp4")

        if not fps:
            fps = self.meta.get('actual_fps', 30)

        # Frames finden
        frame_files = sorted(self.session_path.glob("frame_*.jpg"))
        if not frame_files:
            print("Keine Frame-Dateien gefunden")
            return

        print(f"Konvertiere {len(frame_files)} Frames zu Video...")

        # Ersten Frame lesen für Dimensionen
        first_frame = cv2.imread(str(frame_files[0]))
        height, width = first_frame.shape[:2]

        # Video Writer
        fourcc = cv2.VideoWriter_fourcc(*'mp4v')
        out = cv2.VideoWriter(output_file, fourcc, fps, (width, height))

        for i, frame_file in enumerate(frame_files):
            frame = cv2.imread(str(frame_file))
            out.write(frame)

            if (i + 1) % 100 == 0:
                print(f"  {i + 1}/{len(frame_files)} Frames...")

        out.release()
        print(f"Video erstellt: {output_file}")


def main():
    parser = argparse.ArgumentParser(
        description='JumpAssist Session Analyzer'
    )
    parser.add_argument('session_path', help='Pfad zur Session')
    parser.add_argument('--detect-jumps', action='store_true',
                       help='Sprünge automatisch erkennen')
    parser.add_argument('--threshold', type=float, default=15.0,
                       help='G-Kraft Schwelle für Sprung-Erkennung')
    parser.add_argument('--plot', action='store_true',
                       help='IMU-Daten visualisieren')
    parser.add_argument('--save-plot', type=str,
                       help='Plot als Bild speichern')
    parser.add_argument('--to-video', action='store_true',
                       help='Frames zu Video konvertieren')
    parser.add_argument('--export-jumps', action='store_true',
                       help='Erkannte Sprünge als JSON exportieren')

    args = parser.parse_args()

    analyzer = JumpAssistAnalyzer(args.session_path)
    analyzer.load_session()

    if args.detect_jumps:
        analyzer.detect_jumps(threshold=args.threshold)

    if args.export_jumps:
        analyzer.export_jumps()

    if args.plot or args.save_plot:
        analyzer.plot_imu(save_path=args.save_plot)

    if args.to_video:
        analyzer.frames_to_video()


if __name__ == '__main__':
    main()
