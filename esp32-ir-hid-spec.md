# ESP32-S3 IR-to-USB HID Controller
## Project Specification for Claude Code

### Overview
Build an open-source alternative to the Flirc USB IR receiver using an ESP32-S3-N16R8 dev board. The device receives IR signals from any universal remote and converts them to USB HID keyboard keypresses, allowing control of Kodi (or any application) on a Raspberry Pi or PC.

### Hardware
- **MCU**: ESP32-S3-N16R8 (16MB Flash, 8MB PSRAM)
  - Native USB OTG on GPIO19 (D-) and GPIO20 (D+)
  - Built-in WiFi for configuration interface
- **IR Receiver**: HX-M121 module (38kHz, 3-pin: VCC, GND, DAT)
  - Connect DAT to GPIO4 (or other suitable GPIO)
  - VCC to 3.3V, GND to GND

### Development Environment
- **IDE**: VS Code with PlatformIO extension
- **Framework**: Arduino (for library compatibility)
- **Key Libraries**:
  - `IRremoteESP8266` - IR decoding (supports NEC, RC5, RC6, Sony, Samsung, etc.)
  - `TinyUSB` (via ESP32 Arduino core) - USB HID keyboard emulation
  - `ESPAsyncWebServer` + `AsyncTCP` - Web configuration interface
  - `ArduinoJson` - JSON handling for API/config
  - `Preferences` (built-in) - NVS storage for mappings

### platformio.ini Configuration
```ini
[env:esp32-s3-devkitc-1]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
board_build.mcu = esp32s3
board_build.f_cpu = 240000000L

; USB Configuration - Critical for HID
build_flags = 
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=0
    -DBOARD_HAS_PSRAM
    -DCONFIG_TINYUSB_HID_ENABLED=1

; Libraries
lib_deps = 
    crankyoldgit/IRremoteESP8266@^2.8.6
    me-no-dev/ESPAsyncWebServer@^1.2.3
    me-no-dev/AsyncTCP@^1.1.1
    bblanchon/ArduinoJson@^7.0.0

monitor_speed = 115200
upload_speed = 921600
```

---

## Architecture

### Operating Modes

1. **Normal Mode** (default)
   - Device appears as USB HID Keyboard to host
   - Receives IR codes → looks up in mapping table → sends keystrokes
   - WiFi can be off or in station mode for status/config

2. **Setup Mode** (activated via button hold or web UI)
   - WiFi AP active: SSID "IRRemote-XXXX" (last 4 of MAC)
   - Web UI at http://192.168.4.1
   - Learn mode: capture IR codes and assign to keys

3. **Learning Mode** (sub-mode of Setup)
   - Web UI prompts: "Press remote button for [UP]"
   - Captures IR code (protocol + value)
   - Stores mapping in NVS
   - Visual/audio feedback on capture

### Data Structures

```cpp
// IR Code representation
struct IRCode {
    uint16_t protocol;    // decode_type_t from IRremoteESP8266
    uint64_t value;       // Decoded value
    uint16_t bits;        // Number of bits
    uint32_t address;     // Device address (for protocols that use it)
    uint32_t command;     // Command (for protocols that use it)
};

// Key mapping entry
struct KeyMapping {
    IRCode irCode;
    uint8_t hidKeycode;      // USB HID keycode
    uint8_t hidModifiers;    // Ctrl, Alt, Shift, etc.
    char label[32];          // Human-readable name, e.g., "Play/Pause"
    bool enabled;
};

// Profile template
struct Profile {
    char name[32];
    KeyMapping mappings[64];  // Max 64 buttons per profile
    uint8_t mappingCount;
};
```

### NVS Storage Schema
```
Namespace: "irmappings"
Keys:
  - "map_count" (uint8_t): Number of stored mappings
  - "map_0" through "map_63" (blob): Serialized KeyMapping structs
  - "wifi_ssid" (string): Stored WiFi SSID for station mode
  - "wifi_pass" (string): Stored WiFi password
  - "device_name" (string): Custom device name
```

---

## USB HID Implementation

### USB Descriptor
The device should identify as a standard USB keyboard:
- VID: 0x303A (Espressif) or custom
- PID: 0x1001 (custom)
- Product: "IR Remote Controller"
- Manufacturer: "DIY"

### Key Code Reference (USB HID)
Common Kodi keys needed:
```cpp
// Navigation
#define KEY_UP          0x52
#define KEY_DOWN        0x51
#define KEY_LEFT        0x50
#define KEY_RIGHT       0x4F
#define KEY_ENTER       0x28    // Select
#define KEY_ESCAPE      0x29    // Back
#define KEY_BACKSPACE   0x2A    // Back (alternative)

// Playback
#define KEY_SPACE       0x2C    // Play/Pause
#define KEY_X           0x1B    // Stop
#define KEY_F           0x09    // Fast Forward
#define KEY_R           0x15    // Rewind
#define KEY_PERIOD      0x37    // Skip Forward
#define KEY_COMMA       0x36    // Skip Back

// Kodi-specific
#define KEY_TAB         0x2B    // Fullscreen
#define KEY_I           0x0C    // Info
#define KEY_C           0x06    // Context Menu
#define KEY_M           0x10    // Player Controls
#define KEY_S           0x16    // Shutdown Menu
#define KEY_T           0x17    // Subtitles
#define KEY_A           0x04    // Audio track
#define KEY_P           0x13    // Now Playing
#define KEY_O           0x12    // OSD (codec info)

// Volume (may need consumer control for some hosts)
#define KEY_PLUS        0x2E    // Volume Up
#define KEY_MINUS       0x2D    // Volume Down
#define KEY_F8          0x41    // Mute (Kodi default)

// Numbers
#define KEY_0           0x27
#define KEY_1           0x1E
// ... through KEY_9 = 0x26
```

---

## Web Interface Specification

### Endpoints

**GET /**
- Serve main web application (single-page app)
- Embedded in firmware (PROGMEM or LittleFS)

**GET /api/status**
```json
{
    "mode": "normal|setup|learning",
    "mappingCount": 24,
    "wifiConnected": true,
    "lastIRCode": {
        "protocol": "NEC",
        "value": "0x20DF10EF",
        "timestamp": 1234567890
    }
}
```

**GET /api/mappings**
```json
{
    "mappings": [
        {
            "id": 0,
            "irCode": {
                "protocol": "NEC",
                "value": "0x20DF10EF",
                "bits": 32
            },
            "key": {
                "keycode": 82,
                "modifiers": 0,
                "label": "Up"
            },
            "enabled": true
        }
    ]
}
```

**POST /api/mappings**
- Add or update a mapping
```json
{
    "irCode": { "protocol": "NEC", "value": "0x20DF10EF", "bits": 32 },
    "key": { "keycode": 82, "modifiers": 0, "label": "Up" }
}
```

**DELETE /api/mappings/{id}**
- Delete a specific mapping

**POST /api/learn/start**
- Enter learning mode, returns immediately
```json
{ "targetKey": "Up", "targetKeycode": 82 }
```

**GET /api/learn/status**
- Poll for learning result
```json
{
    "status": "waiting|captured|timeout",
    "capturedCode": { "protocol": "NEC", "value": "0x20DF10EF" }
}
```

**POST /api/learn/confirm**
- Confirm and save the learned mapping

**POST /api/learn/cancel**
- Cancel learning mode

**GET /api/profiles**
- List available profile templates

**POST /api/profiles/load**
- Load a profile template (Kodi, etc.)
```json
{ "profile": "kodi" }
```

**POST /api/wifi**
- Configure WiFi station mode
```json
{ "ssid": "MyNetwork", "password": "secret" }
```

**POST /api/reset**
- Factory reset all mappings

---

## Profile Templates

### Kodi Profile
Pre-populated mappings for common Kodi functions. The web UI should show a visual remote layout where users can click a button and then press the corresponding remote button to learn it.

```cpp
const KeyMapping KODI_PROFILE[] = {
    // Navigation
    { .label = "Up",           .hidKeycode = KEY_UP,      .hidModifiers = 0 },
    { .label = "Down",         .hidKeycode = KEY_DOWN,    .hidModifiers = 0 },
    { .label = "Left",         .hidKeycode = KEY_LEFT,    .hidModifiers = 0 },
    { .label = "Right",        .hidKeycode = KEY_RIGHT,   .hidModifiers = 0 },
    { .label = "Select",       .hidKeycode = KEY_ENTER,   .hidModifiers = 0 },
    { .label = "Back",         .hidKeycode = KEY_ESCAPE,  .hidModifiers = 0 },
    
    // Playback
    { .label = "Play/Pause",   .hidKeycode = KEY_SPACE,   .hidModifiers = 0 },
    { .label = "Stop",         .hidKeycode = KEY_X,       .hidModifiers = 0 },
    { .label = "Fast Forward", .hidKeycode = KEY_F,       .hidModifiers = 0 },
    { .label = "Rewind",       .hidKeycode = KEY_R,       .hidModifiers = 0 },
    { .label = "Skip Forward", .hidKeycode = KEY_PERIOD,  .hidModifiers = 0 },
    { .label = "Skip Back",    .hidKeycode = KEY_COMMA,   .hidModifiers = 0 },
    
    // Info/Menus
    { .label = "Info",         .hidKeycode = KEY_I,       .hidModifiers = 0 },
    { .label = "Context Menu", .hidKeycode = KEY_C,       .hidModifiers = 0 },
    { .label = "OSD",          .hidKeycode = KEY_M,       .hidModifiers = 0 },
    { .label = "Home",         .hidKeycode = KEY_ESCAPE,  .hidModifiers = 0 },
    
    // Audio/Video
    { .label = "Subtitles",    .hidKeycode = KEY_T,       .hidModifiers = 0 },
    { .label = "Audio Track",  .hidKeycode = KEY_A,       .hidModifiers = 0 },
    { .label = "Fullscreen",   .hidKeycode = KEY_TAB,     .hidModifiers = 0 },
    
    // Volume
    { .label = "Volume Up",    .hidKeycode = KEY_PLUS,    .hidModifiers = 0 },
    { .label = "Volume Down",  .hidKeycode = KEY_MINUS,   .hidModifiers = 0 },
    { .label = "Mute",         .hidKeycode = KEY_F8,      .hidModifiers = 0 },
    
    // Numbers 0-9
    { .label = "0",            .hidKeycode = KEY_0,       .hidModifiers = 0 },
    { .label = "1",            .hidKeycode = KEY_1,       .hidModifiers = 0 },
    // ... etc
};
```

### Blank Profile
Start with no mappings, learn everything from scratch.

### Generic Media Profile
Common media keys that work across applications.

---

## File Structure

```
project/
├── platformio.ini
├── src/
│   ├── main.cpp              # Entry point, setup/loop
│   ├── ir_receiver.h/.cpp    # IR receiving and decoding
│   ├── usb_hid.h/.cpp        # USB HID keyboard implementation
│   ├── mapping_store.h/.cpp  # NVS storage for mappings
│   ├── web_server.h/.cpp     # Async web server and API
│   ├── profiles.h            # Built-in profile templates
│   └── config.h              # Pin definitions, constants
├── data/                     # Web UI files (if using LittleFS)
│   ├── index.html
│   ├── app.js
│   └── style.css
└── include/
    └── usb_hid_keys.h        # USB HID keycode definitions
```

---

## Implementation Order

### Phase 1: Basic IR + USB HID (MVP)
1. Set up PlatformIO project with correct ESP32-S3 USB config
2. Implement IR receiving with IRremoteESP8266
3. Implement USB HID keyboard output with TinyUSB
4. Hardcode a few test mappings
5. Verify end-to-end: remote button → USB keystroke

### Phase 2: Storage + Basic Web UI
1. Implement NVS storage for mappings
2. Create basic web server with WiFi AP mode
3. API endpoints for listing/adding/deleting mappings
4. Simple HTML form for testing API

### Phase 3: Learning Mode
1. Implement learning mode state machine
2. Web UI for guided learning flow
3. Visual feedback (could use onboard LED)

### Phase 4: Polish
1. Full web UI with visual remote layout
2. Profile templates (Kodi, etc.)
3. Import/export mappings as JSON
4. Station mode WiFi configuration
5. OTA firmware updates

---

## Testing Checklist

- [ ] IR receiver detects multiple protocols (NEC, RC5, RC6, Sony)
- [ ] USB HID recognized by RPi/Linux without drivers
- [ ] USB HID recognized by Windows without drivers
- [ ] USB HID recognized by macOS without drivers
- [ ] Keystroke timing appropriate (no bounce/repeat issues)
- [ ] NVS survives power cycles
- [ ] Web UI accessible in AP mode
- [ ] Learning mode captures codes reliably
- [ ] Multiple remotes can be learned
- [ ] Device recovers gracefully from errors

---

## Potential Issues & Solutions

### USB HID + WiFi simultaneously
The ESP32-S3 can handle both, but WiFi may cause brief USB timing jitter. For a responsive remote, consider:
- Only enable WiFi AP when in setup mode
- Or use WiFi station mode and accept minor latency

### IR code variations
Some remotes send slightly different codes each press. Solutions:
- Store protocol + command, ignore minor timing variations
- IRremoteESP8266 handles this well with its tolerance settings

### Long press / repeat handling
IR remotes send repeat codes when held. Need to:
- Detect repeat codes and implement key-repeat logic
- Or ignore repeats and only trigger on initial press
- Make this configurable per-mapping

### USB suspend/resume
When host sleeps, USB may suspend. Implement proper suspend handling to avoid issues.

---

## References

- IRremoteESP8266: https://github.com/crankyoldgit/IRremoteESP8266
- ESP32-S3 TinyUSB: https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/usb_device.html
- USB HID Keycodes: https://www.usb.org/sites/default/files/documents/hut1_12v2.pdf
- Kodi Keyboard Controls: https://kodi.wiki/view/Keyboard_controls
- Flirc SDK (reference): https://github.com/flirc/sdk
