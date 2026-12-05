/**
 * PIDController.cpp
 * PD controller implementation for deterministic 1 kHz line tracking.
 */

#include "PIDController.h"
#include <math.h>

PIDController::PIDController(float kp, float kd, int16_t maxOutput)
    : _kp(kp), _kd(kd), _maxOutput(maxOutput) {}

int16_t PIDController::compute(int16_t error) {
    float pTerm = _kp * static_cast<float>(error);
    float dTerm = _kd * static_cast<float>(error - _lastError);
    _lastError = error;

    int32_t output = static_cast<int32_t>(lroundf(pTerm + dTerm));
    return static_cast<int16_t>(constrain(output, -_maxOutput, _maxOutput));
}

void PIDController::reset() {
    _lastError = 0;
}

void PIDController::setGains(float kp, float kd) {
    _kp = kp;
    _kd = kd;
}
