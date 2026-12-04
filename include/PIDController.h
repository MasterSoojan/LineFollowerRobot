/**
 * PIDController.h
 * Proportional-Derivative (PD) closed-loop steering controller.
 */

#pragma once

#include <Arduino.h>

class PIDController {
public:
    PIDController(float kp, float kd, int16_t maxOutput = 255);

    int16_t compute(int16_t error);
    void reset();
    void setGains(float kp, float kd);

private:
    float _kp;
    float _kd;
    int16_t _maxOutput;
    int16_t _lastError = 0;
};
