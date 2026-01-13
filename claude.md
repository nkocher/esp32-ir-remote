# ESP32-S3 IR-to-USB HID Controller

## Project Overview
Building a Flirc-style IR receiver that converts infrared remote signals to USB keyboard inputs for controlling Kodi on a Raspberry Pi.

## Hardware
- ESP32-S3-N16R8 dev board (16MB Flash, 8MB PSRAM)
- HX-M121 IR receiver module (38kHz)
- Two USB-C ports: one for UART (programming), one for OTG (HID output)
- Buttons: RST (reset), BOOT (can be used for mode switching)

## Pin Assignments
- IR Receiver Data: GPIO4
- BOOT Button: GPIO0 (directly accessible, directly on the board)
- USB OTG: GPIO19 (D-), GPIO20 (D+) - directly connected to USB-OTG port

## Development Status

### Current Phase: Phase 2 Complete

### Phase 1: Basic IR + USB HID (MVP) - COMPLETE
- [x] IR receiving with IRremoteESP8266
- [x] USB HID keyboard output
- [x] Hardcoded test mappings (RC6 remote)
- [x] End-to-end test: remote → keystroke

### Phase 2: Storage + Basic Web UI - COMPLETE
- [x] NVS storage for mappings (Preferences library)
- [x] WiFi AP mode (IR-Remote-Config / irremote123)
- [x] Web server with ESP-IDF HTTP server
- [x] API endpoints (/api/lastir, /api/mappings, /api/add, /api/delete, /api/clear)
- [x] Web UI for learning and mapping IR codes

### Phase 3: Learning Mode
- [ ] Learning state machine
- [ ] Web UI for learning flow
- [ ] Visual feedback

### Phase 4: Polish
- [ ] Full web UI with visual remote layout
- [ ] Profile templates (Kodi, etc.)
- [ ] Import/export JSON
- [ ] OTA updates

## Architecture Notes
- Using IRremoteESP8266 library for decoding IR signals from multiple remote protocols
- USB HID via TinyUSB (built into ESP32-S3 Arduino framework)
- UART port used for serial debugging during development (CDC_ON_BOOT=0)
- OTG port is USB HID keyboard device (USB_MODE=1 enables TinyUSB)
- RC6 protocol: uses 12-bit command mask to ignore toggle bit
- 250ms debounce prevents duplicate keystrokes from IR repeats
- Web server uses ESP-IDF native HTTP server (not Arduino WebServer)
- Mappings stored in NVS (Non-Volatile Storage) and persist across reboots

## Known Issues / Bugs
- Arduino WebServer library has include issues on ESP32-S3 with PlatformIO - use ESP-IDF HTTP server instead

## Git Commit Convention
- Use descriptive commit messages
- Commit after each working feature
- Format: "type: description" (e.g., "feat: add IR receiver initialization")
- Types: feat, fix, refactor, docs, test, chore

## Files Overview
- `platformio.ini` - PlatformIO configuration with ESP32-S3 USB settings
- `src/main.cpp` - Main application with IR receive loop and HID output
- `src/config.cpp` - Configuration manager with NVS storage
- `src/webserver.cpp` - Web server with embedded HTML UI
- `include/config.h` - IRMapping struct and ConfigManager class
- `include/webserver.h` - Web server function declarations

## Web Interface
Connect to WiFi AP "IR-Remote-Config" (password: irremote123) and navigate to http://192.168.4.1

Features:
- Live display of received IR codes
- Add/edit/delete IR-to-key mappings
- Dropdown with common keys (arrows, enter, space, letters, etc.)
- Mappings persist in flash storage

## Testing Notes
- IR receiver tested and working - decodes multiple protocols (NEC, Samsung, Sony, etc.)
- USB HID keyboard working - sends keystrokes to connected host via OTG port
- Serial output via UART port at 115200 baud
- Build size: RAM ~17%, Flash ~25%
- macOS shows keyboard setup wizard on first connect - can be dismissed with Escape
