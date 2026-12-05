/**
 * TeleplotDash.h
 * Thread-safe telemetry snapshot and VS Code Teleplot Serial formatter.
 */

#pragma once

#include <Arduino.h>

enum class NavState : uint8_t {
    IDLE       = 0,
    TRACKING   = 1,
    TURNING_90 = 2,
    RECOVERING = 3,
    HOLD_STOP  = 4
};

struct TelemetrySnapshot {
    int16_t  error;
    int16_t  correction;
    int16_t  leftSpeed;
    int16_t  rightSpeed;
    uint8_t  activeSensors;
    uint8_t  sensorMask;
    uint16_t loopHz;
    NavState state;
    bool     buzzerActive;
};

class TeleplotDash {
public:
    static void publish(const TelemetrySnapshot& snap);
    static TelemetrySnapshot readSnapshot();
    static void stream(const TelemetrySnapshot& snap);
};
