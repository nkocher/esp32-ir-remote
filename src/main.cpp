/**
 * ESP32-S3 IR-to-USB HID Controller
 *
 * Receives IR signals and sends USB HID keyboard keystrokes.
 * Debug output goes to UART port, HID output goes to OTG port.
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

// Pin definitions
const uint16_t IR_RECV_PIN = 4;  // GPIO4 for IR receiver data

// IR receiver object
IRrecv irrecv(IR_RECV_PIN);
decode_results results;

// USB HID Keyboard
USBHIDKeyboard Keyboard;

// RC6 IR code to key mappings
// RC6 codes have a toggle bit, so we mask it off (last 10 bits are the command)
// Format: {masked_code, key, description}
struct IRMapping {
    uint16_t code;      // Last 12 bits of IR code (masked)
    uint8_t key;        // USB HID key code
    const char* name;   // Description for debug
};

// Arrow keys and special keys use USB HID codes
#define KEY_UP_ARROW    0xDA
#define KEY_DOWN_ARROW  0xD9
#define KEY_LEFT_ARROW  0xD8
#define KEY_RIGHT_ARROW 0xD7
#define KEY_RETURN      0xB0
#define KEY_BACKSPACE   0xB2
#define KEY_SPACE       0x20

const IRMapping mappings[] = {
    {0x41E, KEY_UP_ARROW,    "Up"},
    {0x41F, KEY_DOWN_ARROW,  "Down"},
    {0x420, KEY_LEFT_ARROW,  "Left"},
    {0x421, KEY_RIGHT_ARROW, "Right"},
    {0x422, KEY_RETURN,      "OK/Enter"},
    {0x423, KEY_BACKSPACE,   "Back"},
    {0x418, KEY_SPACE,       "Play/Pause"},
};
const int NUM_MAPPINGS = sizeof(mappings) / sizeof(mappings[0]);

// Debouncing - ignore repeated signals within this time window
const unsigned long DEBOUNCE_MS = 250;  // 250ms debounce
unsigned long lastKeyTime = 0;
uint16_t lastCommand = 0;

void setup() {
    // Initialize serial for debugging (via UART port)
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("=================================");
    Serial.println("ESP32-S3 IR-to-USB HID Controller");
    Serial.println("=================================");
    Serial.println();

    // Initialize USB HID
    Keyboard.begin();
    USB.begin();
    Serial.println("USB HID Keyboard initialized");

    // Start the IR receiver
    irrecv.enableIRIn();
    Serial.println("IR Receiver enabled on GPIO4");
    Serial.println();

    // Print configured mappings
    Serial.println("Configured mappings:");
    for (int i = 0; i < NUM_MAPPINGS; i++) {
        Serial.print("  ");
        Serial.print(mappings[i].name);
        Serial.print(" (0x");
        Serial.print(mappings[i].code, HEX);
        Serial.println(")");
    }
    Serial.println();
    Serial.println("---------------------------------");
    Serial.println();
}

void loop() {
    // Check if we received an IR signal
    if (irrecv.decode(&results)) {
        // Extract the command portion (mask off toggle bit and header)
        // RC6 codes: the last 10-12 bits contain the button code
        uint16_t command = results.value & 0xFFF;  // Last 12 bits
        unsigned long now = millis();

        // Check if this is a repeat (same command within debounce window)
        bool isRepeat = (command == lastCommand) && (now - lastKeyTime < DEBOUNCE_MS);

        if (!isRepeat) {
            // Print IR info to serial (debug)
            Serial.println("=== IR Signal Received ===");
            Serial.print("Protocol: ");
            Serial.println(typeToString(results.decode_type));
            Serial.print("Command: 0x");
            Serial.println(command, HEX);

            // Look up the mapping
            bool found = false;
            for (int i = 0; i < NUM_MAPPINGS; i++) {
                if (command == mappings[i].code) {
                    Serial.print("Sending key: ");
                    Serial.println(mappings[i].name);
                    Keyboard.write(mappings[i].key);
                    found = true;
                    break;
                }
            }

            if (!found) {
                Serial.println("No mapping found");
            }

            Serial.println("--------------------------");

            // Update debounce tracking
            lastCommand = command;
            lastKeyTime = now;
        }

        // Resume receiving
        irrecv.resume();
    }

    delay(10);
}
