#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <Arduino.h>

void setupWebServer();
void handleWebServer();
void setLastIRCode(uint32_t code);
uint32_t getLastIRCode();

#endif
