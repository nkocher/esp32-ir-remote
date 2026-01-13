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

### Current Phase: Setup
- [x] PlatformIO project created
- [ ] Basic blink test working
- [ ] IR receiver test working
- [ ] USB HID test working

### Phase 1: Basic IR + USB HID (MVP)
- [ ] IR receiving with IRremoteESP8266
- [ ] USB HID keyboard output
- [ ] Hardcoded test mappings
- [ ] End-to-end test: remote → keystroke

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
- UART port used for serial debugging during development
- OTG port will become USB HID keyboard device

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
- Build successful: RAM 6.0% (19684/327680 bytes), Flash 10.4% (347945/3342336 bytes)
- Ready to test IR receiver - connect board via UART port, open serial monitor at 115200 baud
- Point remote at IR receiver and press buttons to see decoded codes
