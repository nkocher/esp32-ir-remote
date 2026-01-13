#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <Preferences.h>

// Maximum number of IR-to-key mappings
#define MAX_MAPPINGS 32

// Mapping structure
struct IRMapping {
    uint32_t irCode;    // IR code (masked)
    uint8_t keyCode;    // USB HID key code
    char name[16];      // Button name for display
};

class ConfigManager {
public:
    ConfigManager();

    void begin();
    void loadMappings();
    void saveMappings();
    void clearMappings();

    // Add/remove mappings
    bool addMapping(uint32_t irCode, uint8_t keyCode, const char* name);
    bool removeMapping(uint32_t irCode);

    // Lookup
    int findMapping(uint32_t irCode);

    // Access mappings
    IRMapping* getMappings() { return mappings; }
    int getMappingCount() { return mappingCount; }

    // WiFi settings
    const char* getAPSSID() { return apSSID; }
    const char* getAPPassword() { return apPassword; }

private:
    Preferences prefs;
    IRMapping mappings[MAX_MAPPINGS];
    int mappingCount;

    char apSSID[32] = "IR-Remote-Config";
    char apPassword[32] = "irremote123";
};

extern ConfigManager config;

#endif
