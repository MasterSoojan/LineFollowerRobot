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
    // Left Motor (TB6612FNG Channel A -> AO1/AO2)
    constexpr uint8_t LEFT_PWM  = 25;
    constexpr uint8_t LEFT_AIN1 = 26;
    constexpr uint8_t LEFT_AIN2 = 27;

    // Right Motor (TB6612FNG Channel B -> BO1/BO2)
    constexpr uint8_t RIGHT_PWM  = 16;
    constexpr uint8_t RIGHT_BIN1 = 17;
    constexpr uint8_t RIGHT_BIN2 = 18;
}

namespace MotorConfig {
    constexpr uint32_t PWM_FREQUENCY_HZ = 20000; // 20 kHz silent hardware MCPWM
}

namespace SensorConfig {
    constexpr uint8_t NUM_SENSORS = 8;
    // Physical chassis orientation: D1 (Far Right: GPIO 36) -> D8 (Far Left: GPIO 19)
    // D7/D8 moved to GPIO 21/19
    constexpr uint8_t PINS[NUM_SENSORS] = {36, 39, 34, 35, 32, 33, 21, 19};
    constexpr uint8_t LINE_DETECTED = 1;
    constexpr int16_t WEIGHTS[NUM_SENSORS] = {-40, -30, -20, -10, 10, 20, 30, 40};
}

namespace IndicatorPins {
    constexpr uint8_t STATUS_LED = 4;
    constexpr uint8_t BUZZER     = 5;
}

namespace DriveConfig {
    constexpr int16_t BASE_SPEED = 130;
    constexpr int16_t SPIN_SPEED = 130; // Crisp reverse-wheel tank spin speed
    constexpr int16_t MAX_SPEED  = 255;
    constexpr int16_t MIN_SPEED  = -255;

    // Aggressive edge-assist when center sensors lose line & outer sensors (D1/D2 or D7/D8) catch it
    constexpr int16_t EDGE_ASSIST_ERROR_MIN = 40;
    constexpr int16_t EDGE_OUTER_FWD_SPEED  = 220;
    constexpr int16_t EDGE_INNER_REV_SPEED  = -180;

    // Drift balancing multipliers (from floor calibration)
    constexpr float LEFT_CALIBRATION  = 1.00f;
    constexpr float RIGHT_CALIBRATION = 0.98f;
}

namespace PIDConfig {
    constexpr float DEFAULT_KP = 2.0f;
    constexpr float DEFAULT_KD = 14.0f;
    constexpr int16_t MAX_CORRECTION = 385; // Allows full -255 reverse on sharp curves (130 - 385)
}

namespace ControlConfig {
    constexpr uint32_t LOOP_PERIOD_MS       = 1;    // 1000 Hz deterministic Core 1 loop
    constexpr uint32_t LINE_LOSS_TIMEOUT_MS = 1200; // Auto-brake if off-track / lifted
    constexpr uint32_t TELEPLOT_INTERVAL_MS = 30;   // ~33 Hz Teleplot output on Core 0
}

namespace NavConfig {
    constexpr uint8_t  TURN_SENSOR_THRESHOLD  = 3;    // >= 3 side sensors = 90-degree junction
    constexpr uint8_t  CHECKPOINT_SENSORS     = 6;    // >= 6 active sensors = checkpoint strip
    constexpr uint32_t CHECKPOINT_BEEP_MS     = 150;

    // 90-degree turn behavior flags
    constexpr bool     USE_TANK_SPIN_FOR_90   = true;  // true = opposite wheel reverses (-SPIN_SPEED / +SPIN_SPEED)
    constexpr int16_t  PIVOT_OUTER_SPEED      = 140;
    constexpr bool     TANK_SPIN_ON_LINE_LOSS = false; // Disable blind tank spins off-curve

    // Debug pause: stop this many ms after a 90-degree turn (0 = run continuously)
    constexpr uint32_t STOP_AFTER_90_TURN_MS  = 0;
}
