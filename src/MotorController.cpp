/**
 * MotorController.cpp
 * Hardware MCPWM implementation for TB6612FNG motor control.
 */

#include "MotorController.h"
#include "RobotConfig.h"
#include <driver/mcpwm.h>

namespace {

struct ChannelConfig {
    mcpwm_timer_t timer;
    uint8_t in1Pin;
    uint8_t in2Pin;
    float calibration;
};

const ChannelConfig LEFT_CH = {
    MCPWM_TIMER_0,
    MotorPins::LEFT_AIN1,
    MotorPins::LEFT_AIN2,
    DriveConfig::LEFT_CALIBRATION
};

const ChannelConfig RIGHT_CH = {
    MCPWM_TIMER_1,
    MotorPins::RIGHT_BIN1,
    MotorPins::RIGHT_BIN2,
    DriveConfig::RIGHT_CALIBRATION
};

void brakeChannel(const ChannelConfig& ch) {
    digitalWrite(ch.in1Pin, HIGH);
    digitalWrite(ch.in2Pin, HIGH);
    mcpwm_set_duty(MCPWM_UNIT_0, ch.timer, MCPWM_GEN_A, 0.0f);
    mcpwm_set_duty_type(MCPWM_UNIT_0, ch.timer, MCPWM_GEN_A, MCPWM_DUTY_MODE_0);
}

void driveChannel(const ChannelConfig& ch, int16_t speed) {
    if (speed == 0) {
        brakeChannel(ch);
        return;
    }

    int16_t scaled = static_cast<int16_t>(speed * ch.calibration);
    if (scaled > 0) {
        digitalWrite(ch.in1Pin, LOW);
        digitalWrite(ch.in2Pin, HIGH);
    } else if (scaled < 0) {
        digitalWrite(ch.in1Pin, HIGH);
        digitalWrite(ch.in2Pin, LOW);
        scaled = -scaled;
    } else {
        brakeChannel(ch);
        return;
    }

    int16_t clamped = constrain(scaled, 0, DriveConfig::MAX_SPEED);
    float dutyPercent = (static_cast<float>(clamped) * 100.0f) / static_cast<float>(DriveConfig::MAX_SPEED);
    mcpwm_set_duty(MCPWM_UNIT_0, ch.timer, MCPWM_GEN_A, dutyPercent);
    mcpwm_set_duty_type(MCPWM_UNIT_0, ch.timer, MCPWM_GEN_A, MCPWM_DUTY_MODE_0);
}

} // namespace

volatile bool MotorController::_emergencyStopped = false;

void MotorController::init() {
    _emergencyStopped = false;

    pinMode(LEFT_CH.in1Pin, OUTPUT);
    pinMode(LEFT_CH.in2Pin, OUTPUT);
    pinMode(RIGHT_CH.in1Pin, OUTPUT);
    pinMode(RIGHT_CH.in2Pin, OUTPUT);

    mcpwm_gpio_init(MCPWM_UNIT_0, MCPWM0A, MotorPins::LEFT_PWM);
    mcpwm_gpio_init(MCPWM_UNIT_0, MCPWM1A, MotorPins::RIGHT_PWM);

    mcpwm_config_t pwmConfig = {};
    pwmConfig.frequency    = MotorConfig::PWM_FREQUENCY_HZ;
    pwmConfig.cmpr_a       = 0.0f;
    pwmConfig.cmpr_b       = 0.0f;
    pwmConfig.duty_mode    = MCPWM_DUTY_MODE_0;
    pwmConfig.counter_mode = MCPWM_UP_COUNTER;

    mcpwm_init(MCPWM_UNIT_0, LEFT_CH.timer,  &pwmConfig);
    mcpwm_init(MCPWM_UNIT_0, RIGHT_CH.timer, &pwmConfig);

    brake();
}

void MotorController::setSpeeds(int16_t left, int16_t right) {
    if (_emergencyStopped) {
        brake();
        return;
    }

    left  = constrain(left,  DriveConfig::MIN_SPEED, DriveConfig::MAX_SPEED);
    right = constrain(right, DriveConfig::MIN_SPEED, DriveConfig::MAX_SPEED);

    if (left == _lastLeft && right == _lastRight) {
        return;
    }
    _lastLeft  = left;
    _lastRight = right;

    driveChannel(LEFT_CH,  left);
    driveChannel(RIGHT_CH, right);
}

void MotorController::tankSpin(int16_t speed, bool spinLeft) {
    if (spinLeft) {
        setSpeeds(-speed, speed);
    } else {
        setSpeeds(speed, -speed);
    }
}

void MotorController::brake() {
    _lastLeft  = 0;
    _lastRight = 0;
    brakeChannel(LEFT_CH);
    brakeChannel(RIGHT_CH);
}

void MotorController::emergencyStop() {
    _emergencyStopped = true;
    brakeChannel(LEFT_CH);
    brakeChannel(RIGHT_CH);
}

bool MotorController::isEmergencyStopped() {
    return _emergencyStopped;
}
