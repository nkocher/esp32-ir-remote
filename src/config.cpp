#include "config.h"

ConfigManager config;

ConfigManager::ConfigManager() : mappingCount(0) {
}

void ConfigManager::begin() {
    prefs.begin("ir-remote", false);
    loadMappings();
}

void ConfigManager::loadMappings() {
    mappingCount = prefs.getInt("count", 0);
    if (mappingCount > MAX_MAPPINGS) mappingCount = MAX_MAPPINGS;

    for (int i = 0; i < mappingCount; i++) {
        char key[16];
        snprintf(key, sizeof(key), "map%d", i);

        // Read mapping as blob
        size_t len = prefs.getBytes(key, &mappings[i], sizeof(IRMapping));
        if (len != sizeof(IRMapping)) {
            // Invalid data, stop here
            mappingCount = i;
            break;
        }
    }

    Serial.print("Loaded ");
    Serial.print(mappingCount);
    Serial.println(" mappings from storage");
}

void ConfigManager::saveMappings() {
    prefs.putInt("count", mappingCount);

    for (int i = 0; i < mappingCount; i++) {
        char key[16];
        snprintf(key, sizeof(key), "map%d", i);
        prefs.putBytes(key, &mappings[i], sizeof(IRMapping));
    }

    Serial.print("Saved ");
    Serial.print(mappingCount);
    Serial.println(" mappings to storage");
}

void ConfigManager::clearMappings() {
    mappingCount = 0;
    prefs.clear();
    Serial.println("Cleared all mappings");
}

bool ConfigManager::addMapping(uint32_t irCode, uint8_t keyCode, const char* name) {
    // Check if mapping already exists
    int idx = findMapping(irCode);
    if (idx >= 0) {
        // Update existing
        mappings[idx].keyCode = keyCode;
        strncpy(mappings[idx].name, name, sizeof(mappings[idx].name) - 1);
        mappings[idx].name[sizeof(mappings[idx].name) - 1] = '\0';
        saveMappings();
        return true;
    }

    // Add new
    if (mappingCount >= MAX_MAPPINGS) {
        Serial.println("Max mappings reached!");
        return false;
    }

    mappings[mappingCount].irCode = irCode;
    mappings[mappingCount].keyCode = keyCode;
    strncpy(mappings[mappingCount].name, name, sizeof(mappings[mappingCount].name) - 1);
    mappings[mappingCount].name[sizeof(mappings[mappingCount].name) - 1] = '\0';
    mappingCount++;

    saveMappings();
    return true;
}

bool ConfigManager::removeMapping(uint32_t irCode) {
    int idx = findMapping(irCode);
    if (idx < 0) return false;

    // Shift remaining mappings down
    for (int i = idx; i < mappingCount - 1; i++) {
        mappings[i] = mappings[i + 1];
    }
    mappingCount--;

    saveMappings();
    return true;
}

int ConfigManager::findMapping(uint32_t irCode) {
    for (int i = 0; i < mappingCount; i++) {
        if (mappings[i].irCode == irCode) {
            return i;
        }
    }
    return -1;
}
