# JumpAssist Makefile
# Schnelle Befehle für Build und Deploy

VENV = .venv
PIO = $(VENV)/bin/pio
PYTHON = $(VENV)/bin/python

.PHONY: all build upload monitor clean analyze help

help:
	@echo "JumpAssist Build System"
	@echo "======================"
	@echo ""
	@echo "Firmware:"
	@echo "  make build    - Firmware kompilieren"
	@echo "  make upload   - Firmware auf MEMENTO flashen"
	@echo "  make monitor  - Serial Monitor öffnen"
	@echo "  make clean    - Build-Dateien löschen"
	@echo ""
	@echo "Tools:"
	@echo "  make download - Sessions vom MEMENTO laden"
	@echo "  make analyze  - Letzte Session analysieren"
	@echo ""
	@echo "Setup:"
	@echo "  make setup    - Entwicklungsumgebung einrichten"

setup:
	python3 -m venv $(VENV)
	$(VENV)/bin/pip install platformio
	$(VENV)/bin/pip install -r tools/requirements.txt
	@echo "Setup abgeschlossen! Nutze 'make build' zum Kompilieren."

build:
	cd jumpassist && $(PIO) run

upload:
	cd jumpassist && $(PIO) run --target upload

monitor:
	cd jumpassist && $(PIO) device monitor

clean:
	cd jumpassist && $(PIO) run --target clean
	rm -rf jumpassist/.pio

download:
	$(PYTHON) tools/wifi_download.py --download

analyze:
	@LATEST=$$(ls -t downloads 2>/dev/null | head -1); \
	if [ -n "$$LATEST" ]; then \
		$(PYTHON) tools/analyze_session.py downloads/$$LATEST --detect-jumps --plot; \
	else \
		echo "Keine Sessions gefunden. Erst 'make download' ausführen."; \
	fi

all: build
