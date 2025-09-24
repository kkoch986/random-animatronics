# Jumping Warewolf Animatronic Controller Makefile
# Requires PlatformIO to be installed

# Default target
.PHONY: all build upload monitor clean help

# Variables
ENV = esp32dev
PORT ?= /dev/ttyUSB0

all: build

# Build the animatronic controller
build:
	@echo "Building jumping warewolf animatronic controller..."
	pio run -e $(ENV)

# Upload firmware to ESP32
upload:
	@echo "Uploading to animatronic controller..."
	pio run -e $(ENV) --upload-port $(PORT) -t upload

# Upload and start serial monitor
upload-monitor: upload monitor

# Start serial monitor
monitor:
	@echo "Starting serial monitor..."
	pio device monitor -p $(PORT) -b 115200

# Clean build files
clean:
	@echo "Cleaning build files..."
	pio run -e $(ENV) -t clean

# Clean all (including dependencies)
clean-all:
	@echo "Cleaning all files..."
	rm -rf .pio

# Install/update dependencies
deps:
	@echo "Installing dependencies..."
	pio pkg install

# Format code
format:
	@echo "Formatting code..."
	pio run -e $(ENV) -t format

# Check for updates
check:
	@echo "Checking for updates..."
	pio pkg outdated
	pio platform show espressif32

# Build and upload in one command
flash: build upload

# Development workflow: build, upload, and monitor
dev: build upload monitor

# Show help
help:
	@echo "Jumping Warewolf Animatronic Controller"
	@echo ""
	@echo "Available targets:"
	@echo "  build          - Build the animatronic controller"
	@echo "  upload         - Upload firmware to ESP32"
	@echo "  monitor        - Start serial monitor"
	@echo "  upload-monitor - Upload and start monitor"
	@echo "  clean          - Clean build files"
	@echo "  clean-all      - Clean all files including dependencies"
	@echo "  deps           - Install/update dependencies"
	@echo "  format         - Format source code"
	@echo "  check          - Check for library/platform updates"
	@echo "  flash          - Build and upload"
	@echo "  dev            - Build, upload, and monitor (development)"
	@echo "  help           - Show this help"
	@echo ""
	@echo "Variables:"
	@echo "  PORT          - Serial port (default: /dev/ttyACM0)"
	@echo "  ENV           - PlatformIO environment (default: esp32dev)"
	@echo ""
	@echo "Examples:"
	@echo "  make build"
	@echo "  make flash"
	@echo "  make dev"
	@echo "  make upload PORT=/dev/ttyUSB0"
