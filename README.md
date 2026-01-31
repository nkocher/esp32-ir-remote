# ESP32-S3 IR-to-USB HID Controller

A Flirc-style IR receiver that converts infrared remote signals to USB keyboard inputs. Built for controlling Kodi on a Raspberry Pi, but works with any application that accepts keyboard input.

## Hardware

- **ESP32-S3-N16R8** dev board (16MB Flash, 8MB PSRAM)
- **HX-M121** IR receiver module (38kHz)

### Pin Assignments

| Function | Pin |
|---|---|
| IR Receiver Data | GPIO4 |
| BOOT Button | GPIO0 |
| USB OTG | GPIO19 (D-), GPIO20 (D+) |

The ESP32-S3 board has two USB-C ports: one for UART (programming/debug) and one for OTG (HID output to host).

## Features

- Decodes IR signals from multiple remote protocols (NEC, Samsung, Sony, RC6, etc.)
- Sends USB HID keyboard keystrokes to the connected host
- Web-based configuration UI for mapping IR codes to keys
- Mappings persist in flash storage (NVS)
- 250ms debounce to prevent duplicate keystrokes from IR repeats

## Building

This project uses [PlatformIO](https://platformio.org/).

```bash
# Build
pio run

# Upload via UART port
pio run -t upload

# Monitor serial output (UART port, 115200 baud)
pio device monitor
```

## Configuration

1. Power on the device
2. Connect to WiFi AP **IR-Remote-Config** (password: `irremote123`)
3. Open http://192.168.4.1 in a browser
4. Point your remote at the IR receiver and press buttons — codes appear in the web UI
5. Assign keyboard keys to each IR code using the dropdown
6. Mappings are saved to flash and persist across reboots

## Dependencies

- [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266) — IR signal decoding
- TinyUSB (built into ESP32-S3 Arduino framework) — USB HID keyboard
- ESP-IDF HTTP server (built-in) — web configuration interface

## License

MIT — see [LICENSE](LICENSE).
