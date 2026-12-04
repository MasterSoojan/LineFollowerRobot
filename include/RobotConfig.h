/**
 * RobotConfig.h
 * Central configuration for ESP32 Line Follower Robot pins, constants, and tuning.
 */

#pragma once

#include <Arduino.h>
#include "Secrets.h"

namespace NetworkConfig {
    constexpr const char* WIFI_SSID     = SecretConfig::WIFI_SSID;
    constexpr const char* WIFI_PASSWORD = SecretConfig::WIFI_PASSWORD;
    constexpr const char* OTA_PASSWORD  = SecretConfig::OTA_PASSWORD;
    constexpr const char* OTA_HOSTNAME  = "line-follower-robot";
    constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 6000;
}

namespace MotorPins {
    // Left Motor (TB6612FNG Channel A)
    constexpr uint8_t LEFT_PWM  = 25;
    constexpr uint8_t LEFT_AIN1 = 26;
    constexpr uint8_t LEFT_AIN2 = 27;

    // Right Motor (TB6612FNG Channel B)
    constexpr uint8_t RIGHT_PWM  = 16;
    constexpr uint8_t RIGHT_BIN1 = 17;
    constexpr uint8_t RIGHT_BIN2 = 18;
}

namespace SensorConfig {
    constexpr uint8_t NUM_SENSORS = 8;
    // D1 (Far Right: GPIO 36) -> D8 (Far Left: GPIO 23)
    constexpr uint8_t PINS[NUM_SENSORS] = {36, 39, 34, 35, 32, 33, 22, 23};
    constexpr uint8_t LINE_DETECTED = 1;
    constexpr int16_t WEIGHTS[NUM_SENSORS] = {-40, -30, -20, -10, 10, 20, 30, 40};
}

namespace IndicatorPins {
    constexpr uint8_t STATUS_LED = 4;
    constexpr uint8_t BUZZER     = 5;
}

namespace DriveConfig {
    constexpr int16_t BASE_SPEED = 130;
    constexpr int16_t SPIN_SPEED = 110;
    constexpr int16_t MAX_SPEED  = 255;
    constexpr int16_t MIN_SPEED  = -255;

    // Drift balancing multipliers (from floor calibration)
    constexpr float LEFT_CALIBRATION  = 1.00f;
    constexpr float RIGHT_CALIBRATION = 0.98f;
}

namespace PIDConfig {
    constexpr float DEFAULT_KP = 2.0f;
    constexpr float DEFAULT_KD = 14.0f;
}
