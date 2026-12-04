/**
 * WiFiOTA.h
 * Wireless Wi-Fi & ArduinoOTA manager with emergency motor brake.
 */

#pragma once

#include <Arduino.h>
#include <WiFi.h>

class WiFiOTA {
public:
    static void init();
    static void handle();
    static bool isConnected();
    static bool isUpdating();
    static IPAddress getIP();
    static void emergencyBrake();

private:
    static bool _connected;
    static bool _updating;
};
