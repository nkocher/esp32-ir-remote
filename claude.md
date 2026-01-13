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

### Current Phase: Phase 1 MVP
- [x] PlatformIO project created
- [x] IR receiver test working

### Phase 1: Basic IR + USB HID (MVP)
- [x] IR receiving with IRremoteESP8266
- [x] USB HID keyboard output
- [ ] Hardcoded test mappings
- [x] End-to-end test: remote → keystroke

### Phase 2: Storage + Basic Web UI
- [ ] NVS storage for mappings
- [ ] WiFi AP mode
- [ ] Basic web server
- [ ] API endpoints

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
- OTG port will become USB HID keyboard device (USB_MODE=1 enables TinyUSB)

## Known Issues / Bugs
(Track issues here as they arise)

## Git Commit Convention
- Use descriptive commit messages
- Commit after each working feature
- Format: "type: description" (e.g., "feat: add IR receiver initialization")
- Types: feat, fix, refactor, docs, test, chore

## Files Overview
- `platformio.ini` - PlatformIO configuration with ESP32-S3 USB settings
- `src/main.cpp` - Main application (currently IR receiver test)
- `include/` - Header files (empty for now)
- `lib/` - Project-specific libraries (empty for now)
- `test/` - Test files (empty for now)

## Testing Notes
- IR receiver tested and working - decodes multiple protocols (NEC, Samsung, Sony, etc.)
- USB HID keyboard working - sends keystrokes to connected host via OTG port
- Serial output via UART port at 115200 baud
- Build size: RAM ~10%, Flash ~12%
- macOS shows keyboard setup wizard on first connect - can be dismissed with Escape
