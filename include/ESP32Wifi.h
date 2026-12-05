/**
 * ESP32Wifi.h - Legacy wrapper forwarding to WiFiOTA for tools compatibility.
 */

#pragma once

#include "WiFiOTA.h"

inline void setupOTA()  { WiFiOTA::init(); }
inline void handleOTA() { WiFiOTA::handle(); }
