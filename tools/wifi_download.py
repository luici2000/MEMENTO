#!/usr/bin/env python3
"""
JumpAssist WiFi Downloader
Lädt Sessions vom MEMENTO Board herunter

Usage:
    python wifi_download.py              # Alle Sessions auflisten
    python wifi_download.py --download   # Alle Sessions herunterladen
    python wifi_download.py --session SESSION_NAME  # Bestimmte Session
"""

import os
import sys
import json
import argparse
import urllib.request
import urllib.error
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

MEMENTO_IP = "192.168.4.1"
MEMENTO_URL = f"http://{MEMENTO_IP}"


def check_connection():
    """Prüft Verbindung zum MEMENTO"""
    try:
        urllib.request.urlopen(MEMENTO_URL, timeout=3)
        return True
    except urllib.error.URLError:
        return False


def get_sessions():
    """Holt Liste aller Sessions"""
    try:
        url = f"{MEMENTO_URL}/api/sessions"
        with urllib.request.urlopen(url, timeout=10) as response:
            return json.loads(response.read().decode())
    except Exception as e:
        print(f"Fehler beim Abrufen der Sessions: {e}")
        return []


def download_file(url: str, local_path: Path):
    """Lädt einzelne Datei herunter"""
    try:
        local_path.parent.mkdir(parents=True, exist_ok=True)
        urllib.request.urlretrieve(url, str(local_path))
        return True
    except Exception as e:
        print(f"  Fehler: {local_path.name} - {e}")
        return False


def download_session(session: dict, output_dir: Path):
    """Lädt komplette Session herunter"""
    session_name = session['name']
    session_path = session['path']
    files = session['files']

    print(f"\nDownloading: {session_name}")
    print(f"  {len(files)} Dateien...")

    local_dir = output_dir / session_name
    local_dir.mkdir(parents=True, exist_ok=True)

    # Dateien parallel herunterladen
    def download_one(filename):
        url = f"{MEMENTO_URL}/download{session_path}/{filename}"
        local_file = local_dir / filename
        if local_file.exists():
            return True  # Überspringe existierende
        return download_file(url, local_file)

    with ThreadPoolExecutor(max_workers=4) as executor:
        results = list(executor.map(download_one, files))

    success = sum(results)
    print(f"  {success}/{len(files)} Dateien heruntergeladen")

    # Meta-Info speichern
    if session.get('meta'):
        meta_file = local_dir / "meta.json"
        with open(meta_file, 'w') as f:
            json.dump(session['meta'], f, indent=2)

    return success == len(files)


def main():
    parser = argparse.ArgumentParser(
        description='JumpAssist WiFi Downloader'
    )
    parser.add_argument('--download', '-d', action='store_true',
                       help='Sessions herunterladen')
    parser.add_argument('--session', '-s', type=str,
                       help='Bestimmte Session herunterladen')
    parser.add_argument('--output', '-o', type=str, default='./downloads',
                       help='Ausgabe-Verzeichnis')
    parser.add_argument('--ip', type=str, default=MEMENTO_IP,
                       help='MEMENTO IP-Adresse')

    args = parser.parse_args()

    global MEMENTO_IP, MEMENTO_URL
    MEMENTO_IP = args.ip
    MEMENTO_URL = f"http://{MEMENTO_IP}"

    print("JumpAssist WiFi Downloader")
    print("=" * 40)

    # Verbindung prüfen
    print(f"Verbinde mit {MEMENTO_IP}...", end=" ")
    if not check_connection():
        print("FEHLER")
        print("\nKeine Verbindung zum MEMENTO Board!")
        print("1. Mit WLAN 'JumpAssist' verbinden")
        print("2. Passwort: jump1234")
        print("3. Erneut versuchen")
        sys.exit(1)
    print("OK")

    # Sessions abrufen
    sessions = get_sessions()
    if not sessions:
        print("Keine Sessions gefunden.")
        sys.exit(0)

    print(f"\n{len(sessions)} Session(s) gefunden:")
    for i, s in enumerate(sessions):
        meta = s.get('meta', {})
        duration = meta.get('duration_ms', 0) / 1000
        frames = meta.get('video_frames', 0)
        print(f"  [{i+1}] {s['name']}")
        print(f"      Dauer: {duration:.1f}s | Frames: {frames} | "
              f"Dateien: {len(s['files'])}")

    if not args.download and not args.session:
        print("\nZum Herunterladen: --download oder --session SESSION_NAME")
        return

    output_dir = Path(args.output)

    if args.session:
        # Bestimmte Session
        session = next((s for s in sessions if s['name'] == args.session), None)
        if not session:
            print(f"Session nicht gefunden: {args.session}")
            sys.exit(1)
        download_session(session, output_dir)
    else:
        # Alle Sessions
        for session in sessions:
            download_session(session, output_dir)

    print(f"\nDownloads gespeichert in: {output_dir.absolute()}")


if __name__ == '__main__':
    main()
