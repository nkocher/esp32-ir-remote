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
    Serial.println("Connect OTG port to target device.");
    Serial.println("Press any IR remote button to send 'a' keystroke.");
    Serial.println("---------------------------------");
    Serial.println();
}

void loop() {
    // Check if we received an IR signal
    if (irrecv.decode(&results)) {
        // Print IR info to serial (debug)
        Serial.println("=== IR Signal Received ===");
        Serial.print("Protocol: ");
        Serial.println(typeToString(results.decode_type));
        Serial.print("Value: 0x");
        Serial.println(resultToHexidecimal(&results));

        // Send a test keystroke
        Serial.println("Sending keystroke: 'a'");
        Keyboard.write('a');

        Serial.println("--------------------------");
        Serial.println();

        // Resume receiving
        irrecv.resume();
    }

    delay(10);
}
