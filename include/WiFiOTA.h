/**
 * WiFiOTA.h
 * Wireless Wi-Fi & ArduinoOTA manager with emergency motor cutoff callback.
 */

#pragma once

#include <Arduino.h>
#include <WiFi.h>

class WiFiOTA {
public:
    using EmergencyStopFn = void (*)();

    static void init(EmergencyStopFn stopCallback = nullptr);
    static void handle();
    static bool isConnected();
    static bool isUpdating();
    static IPAddress getIP();
    static void emergencyBrake();

private:
    static void startOTAIfReady();
    static bool _otaStarted;
    static volatile bool _updating;
    static EmergencyStopFn _stopCallback;
};
