/**
 * ESP32-S3 IR Receiver Test
 *
 * This test program verifies that the IR receiver (HX-M121) is working correctly.
 * It uses the IRremoteESP8266 library to decode IR signals and prints them to serial.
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

// Pin definitions
const uint16_t IR_RECV_PIN = 4;  // GPIO4 for IR receiver data

// IR receiver object
IRrecv irrecv(IR_RECV_PIN);
decode_results results;

void setup() {
    // Initialize serial for debugging (via UART port)
    Serial.begin(115200);
    delay(1000);  // Brief delay for serial to initialize

    Serial.println();
    Serial.println("=================================");
    Serial.println("ESP32-S3 IR Receiver Test");
    Serial.println("=================================");
    Serial.println();
    Serial.print("IR Receiver Pin: GPIO");
    Serial.println(IR_RECV_PIN);
    Serial.println();
    Serial.println("Point your remote at the IR receiver");
    Serial.println("and press buttons to see the codes.");
    Serial.println();
    Serial.println("---------------------------------");

    // Start the IR receiver
    irrecv.enableIRIn();
    Serial.println("IR Receiver enabled - waiting for signals...");
    Serial.println();
}

void loop() {
    // Check if we received an IR signal
    if (irrecv.decode(&results)) {
        Serial.println("=== IR Signal Received ===");

        // Print the protocol type
        Serial.print("Protocol: ");
        Serial.println(typeToString(results.decode_type));

        // Print the value in hex
        Serial.print("Value: 0x");
        Serial.println(resultToHexidecimal(&results));

        // Print the number of bits
        Serial.print("Bits: ");
        Serial.println(results.bits);

        // Print the raw timing data (useful for debugging unknown protocols)
        Serial.print("Raw Timing (");
        Serial.print(results.rawlen);
        Serial.println(" entries):");

        // Print command if available (for protocols that have it)
        if (results.command > 0) {
            Serial.print("Command: 0x");
            Serial.println(results.command, HEX);
        }

        // Print address if available (for protocols that have it)
        if (results.address > 0) {
            Serial.print("Address: 0x");
            Serial.println(results.address, HEX);
        }

        Serial.println("--------------------------");
        Serial.println();

        // Resume receiving
        irrecv.resume();
    }

    // Small delay to prevent watchdog issues
    delay(10);
}
