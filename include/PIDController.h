/**
 * PIDController.h
 * Proportional-Derivative (PD) closed-loop steering controller.
 */

#pragma once

#include <Arduino.h>

class PIDController {
public:
    /** Construct a PD controller clamped to [-maxOutput, +maxOutput]. */
    PIDController(float kp, float kd, int16_t maxOutput = 255);

    /** Compute bounded steering correction from signed line error (positive = line is left). */
    int16_t compute(int16_t error);

    /** Clear derivative history so stale error does not spike after turns or restarts. */
    void reset();

    /** Update Kp and Kd gains dynamically. */
    void setGains(float kp, float kd);

private:
    float _kp;
    float _kd;
    int16_t _maxOutput;
    int16_t _lastError = 0;
};
