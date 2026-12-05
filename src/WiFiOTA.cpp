/**
 * WiFiOTA.cpp
 * Wi-Fi & ArduinoOTA service with emergency short-brake cutoff and lazy OTA bind.
 */

#include "WiFiOTA.h"
#include "RobotConfig.h"
#include <ArduinoOTA.h>

bool WiFiOTA::_otaStarted = false;
volatile bool WiFiOTA::_updating = false;
WiFiOTA::EmergencyStopFn WiFiOTA::_stopCallback = nullptr;

void WiFiOTA::emergencyBrake() {
    if (_stopCallback != nullptr) {
        _stopCallback();
    } else {
        pinMode(MotorPins::LEFT_AIN1, OUTPUT);
        pinMode(MotorPins::LEFT_AIN2, OUTPUT);
        pinMode(MotorPins::RIGHT_BIN1, OUTPUT);
        pinMode(MotorPins::RIGHT_BIN2, OUTPUT);
        pinMode(MotorPins::LEFT_PWM, OUTPUT);
        pinMode(MotorPins::RIGHT_PWM, OUTPUT);

        digitalWrite(MotorPins::LEFT_AIN1, HIGH);
        digitalWrite(MotorPins::LEFT_AIN2, HIGH);
        digitalWrite(MotorPins::RIGHT_BIN1, HIGH);
        digitalWrite(MotorPins::RIGHT_BIN2, HIGH);
        analogWrite(MotorPins::LEFT_PWM, 0);
        analogWrite(MotorPins::RIGHT_PWM, 0);
    }

    pinMode(IndicatorPins::STATUS_LED, OUTPUT);
    digitalWrite(IndicatorPins::STATUS_LED, HIGH);
}

void WiFiOTA::startOTAIfReady() {
    if (_otaStarted || WiFi.status() != WL_CONNECTED) {
        return;
    }

    ArduinoOTA.onStart([]() {
        _updating = true;
        emergencyBrake();
        Serial.println("\n[OTA] Update started — emergency brake engaged.");
    });

    ArduinoOTA.onEnd([]() {
        _updating = false;
        Serial.println("\n[OTA] Update complete. Rebooting...");
    });

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        if (total > 0) {
            Serial.printf("[OTA] Progress: %u%%\r", (progress * 100U) / total);
        }
    });

    ArduinoOTA.onError([](ota_error_t error) {
        _updating = false;
        Serial.printf("\n[OTA] Error [%u]\n", error);
    });

    ArduinoOTA.setHostname(NetworkConfig::OTA_HOSTNAME);
    ArduinoOTA.setPassword(NetworkConfig::OTA_PASSWORD);
    ArduinoOTA.begin();
    _otaStarted = true;

    Serial.printf("[+] Wi-Fi Connected | IP: %s | Hostname: %s.local\n",
                  WiFi.localIP().toString().c_str(),
                  NetworkConfig::OTA_HOSTNAME);
}

void WiFiOTA::init(EmergencyStopFn stopCallback) {
    _stopCallback = stopCallback;
    Serial.printf("\n[WiFi] Connecting to \"%s\"...\n", NetworkConfig::WIFI_SSID);

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    WiFi.begin(NetworkConfig::WIFI_SSID, NetworkConfig::WIFI_PASSWORD);

    uint32_t startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED &&
           (millis() - startAttemptTime < NetworkConfig::WIFI_CONNECT_TIMEOUT_MS)) {
        delay(250);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        startOTAIfReady();
    } else {
        Serial.println("[-] Wi-Fi initial wait timed out — will auto-bind OTA when connected.");
    }
}

void WiFiOTA::handle() {
    if (WiFi.status() == WL_CONNECTED) {
        startOTAIfReady();
        ArduinoOTA.handle();
    }
}

bool WiFiOTA::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

bool WiFiOTA::isUpdating() {
    return _updating;
}

IPAddress WiFiOTA::getIP() {
    return WiFi.localIP();
}
