/**
 * MotorController.h
 * TB6612FNG dual H-Bridge motor driver using ESP32 Hardware MCPWM (20 kHz).
 */

#pragma once

#include <Arduino.h>

class MotorController {
public:
    /** Initialize 20 kHz ESP32 hardware MCPWM timers for left and right TB6612FNG channels. */
    void init();

    /** Command signed wheel PWM speeds in [-255, +255] with per-motor calibration applied. */
    void setSpeeds(int16_t left, int16_t right);

    /** Spin in place around the robot center at the given PWM magnitude. */
    void tankSpin(int16_t speed, bool spinLeft);

    /** Engage TB6612FNG active short-brake (IN1=HIGH, IN2=HIGH) on both motors. */
    void brake();

    // Static emergency cutoff safe to invoke from OTA callbacks on Core 0
    static void emergencyStop();
    static bool isEmergencyStopped();

private:
    static volatile bool _emergencyStopped;

    int16_t _lastLeft  = 0;
    int16_t _lastRight = 0;
};
