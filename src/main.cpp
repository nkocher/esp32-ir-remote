/**
 * ESP32-S3 IR-to-USB HID Controller
 *
 * Receives IR signals and sends USB HID keyboard keystrokes.
 * Debug output goes to UART port, HID output goes to OTG port.
 * Web interface for configuration at 192.168.4.1
 *
 * Hardware connections:
 *   IR Receiver VCC  -> 3.3V
 *   IR Receiver GND  -> GND
 *   IR Receiver DAT  -> GPIO4
 */

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRutils.h>
#include "USB.h"
#include "USBHIDKeyboard.h"
#include "config.h"
#include "webserver.h"

// Pin definitions
const uint16_t IR_RECV_PIN = 4;  // GPIO4 for IR receiver data

// IR receiver object
IRrecv irrecv(IR_RECV_PIN);
decode_results results;

// USB HID Keyboard
USBHIDKeyboard Keyboard;

// Debouncing
const unsigned long DEBOUNCE_MS = 250;
unsigned long lastKeyTime = 0;
uint32_t lastCommand = 0;

void setup() {
    // Initialize serial for debugging (via UART port)
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("=================================");
    Serial.println("ESP32-S3 IR-to-USB HID Controller");
    Serial.println("=================================");
    Serial.println();

    // Initialize config (NVS storage)
    config.begin();

    // Initialize USB HID
    Keyboard.begin();
    USB.begin();
    Serial.println("USB HID Keyboard initialized");

    // Start the IR receiver
    irrecv.enableIRIn();
    Serial.println("IR Receiver enabled on GPIO4");

    // Start WiFi and web server
    setupWebServer();

    Serial.println();
    Serial.println("Ready! Connect to WiFi AP to configure.");
    Serial.println("---------------------------------");
    Serial.println();
}

void loop() {
    // Check if we received an IR signal
    if (irrecv.decode(&results)) {
        // Extract the command portion (mask for RC6)
        uint32_t command = results.value & 0xFFF;  // Last 12 bits
        unsigned long now = millis();

        // Update last IR code for web UI learning
        setLastIRCode(command);

        // Check if this is a repeat
        bool isRepeat = (command == lastCommand) && (now - lastKeyTime < DEBOUNCE_MS);

        if (!isRepeat) {
            Serial.println("=== IR Signal Received ===");
            Serial.print("Protocol: ");
            Serial.println(typeToString(results.decode_type));
            Serial.print("Command: 0x");
            Serial.println(command, HEX);

            // Look up the mapping
            int idx = config.findMapping(command);
            if (idx >= 0) {
                IRMapping* mappings = config.getMappings();
                Serial.print("Sending key: ");
                Serial.println(mappings[idx].name);
                Keyboard.write(mappings[idx].keyCode);
            } else {
                Serial.println("No mapping found");
            }

            Serial.println("--------------------------");

            lastCommand = command;
            lastKeyTime = now;
        }

        irrecv.resume();
    }

    // Handle web server requests
    handleWebServer();

    delay(10);
}
