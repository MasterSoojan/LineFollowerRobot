/**
 * StateNavigator.cpp
 * Implementation of non-blocking PD tracking + 90-degree Vault turn logic.
 */

#include "StateNavigator.h"
#include "RobotConfig.h"

StateNavigator::StateNavigator(PIDController& pid) : _pid(pid) {}

void StateNavigator::reset() {
    _state            = NavState::IDLE;
    _lockedTurn       = TurnDir::NONE;
    _lastKnownError   = 0;
    _lineLostAtMs     = 0;
    _turnStartedAtMs  = 0;
    _postTurnStopAtMs = 0;
    _holdOffLineAtMs  = 0;
    _beepUntilMs      = 0;
    _pid.reset();
}

void StateNavigator::applyTurnCommand(DriveCommand& cmd, bool turnLeft) {
    if (NavConfig::USE_TANK_SPIN_FOR_90) {
        cmd.leftSpeed  = turnLeft ? -DriveConfig::SPIN_SPEED :  DriveConfig::SPIN_SPEED;
        cmd.rightSpeed = turnLeft ?  DriveConfig::SPIN_SPEED : -DriveConfig::SPIN_SPEED;
    } else {
        cmd.leftSpeed  = turnLeft ? 0 : NavConfig::PIVOT_OUTER_SPEED;
        cmd.rightSpeed = turnLeft ? NavConfig::PIVOT_OUTER_SPEED : 0;
    }
    cmd.brake = false;
}

DriveCommand StateNavigator::step(const SensorReading& reading, uint32_t nowMs) {
    DriveCommand cmd = {0, 0, reading.error, 0, true, false, _state};

    // ------------------------------------------------------------------------
    // 1. HOLD_STOP: Post-turn inspection pause (auto-rearms when lifted >400ms)
    // ------------------------------------------------------------------------
    if (_state == NavState::HOLD_STOP) {
        if (reading.activeCount == 0) {
            if (_holdOffLineAtMs == 0) {
                _holdOffLineAtMs = nowMs;
            } else if (nowMs - _holdOffLineAtMs >= 400) {
                reset();
            }
        } else {
            _holdOffLineAtMs = 0;
        }
        cmd.state    = _state;
        cmd.buzzerOn = (nowMs < _beepUntilMs);
        return cmd;
    }

    // ------------------------------------------------------------------------
    // 2. IDLE: Wait calmly in short-brake until placed on the black line
    // ------------------------------------------------------------------------
    if (_state == NavState::IDLE) {
        if (reading.activeCount > 0) {
            _pid.reset();
            _lockedTurn       = TurnDir::NONE;
            _postTurnStopAtMs = 0;
            _lineLostAtMs     = 0;
            _state            = NavState::TRACKING;
        } else {
            cmd.state    = _state;
            cmd.buzzerOn = (nowMs < _beepUntilMs);
            return cmd;
        }
    }

    // ------------------------------------------------------------------------
    // 3. TURNING_90: Execute locked 90-degree pivot/spin until D4/D5 re-acquires
    // ------------------------------------------------------------------------
    if (_state == NavState::TURNING_90) {
        if (reading.centerActive) {
            // Re-centered on the perpendicular leg: hand steering back to PD tracking
            _lockedTurn = TurnDir::NONE;
            _pid.reset();
            _state = NavState::TRACKING;
            if (NavConfig::STOP_AFTER_90_TURN_MS > 0) {
                _postTurnStopAtMs = nowMs + NavConfig::STOP_AFTER_90_TURN_MS;
            }
        } else if ((NavConfig::STOP_AFTER_90_TURN_MS > 0 &&
                    (nowMs - _turnStartedAtMs >= NavConfig::STOP_AFTER_90_TURN_MS)) ||
                   (nowMs - _turnStartedAtMs >= ControlConfig::LINE_LOSS_TIMEOUT_MS)) {
            // Safety cutoff if the perpendicular line is missed past LINE_LOSS_TIMEOUT_MS
            _lockedTurn      = TurnDir::NONE;
            _holdOffLineAtMs = 0;
            _beepUntilMs     = nowMs + 100;
            _state           = (NavConfig::STOP_AFTER_90_TURN_MS > 0) ? NavState::HOLD_STOP : NavState::IDLE;
            cmd.state        = _state;
            cmd.buzzerOn     = true;
            return cmd;
        } else {
            applyTurnCommand(cmd, _lockedTurn == TurnDir::LEFT);
            cmd.state    = _state;
            cmd.buzzerOn = (nowMs < _beepUntilMs);
            return cmd;
        }
    }

    // ------------------------------------------------------------------------
    // 4. RECOVERING (Only active if TANK_SPIN_ON_LINE_LOSS is enabled)
    // ------------------------------------------------------------------------
    if (_state == NavState::RECOVERING) {
        if (reading.activeCount > 0) {
            _pid.reset();
            _state = NavState::TRACKING;
        } else if (nowMs - _lineLostAtMs >= ControlConfig::LINE_LOSS_TIMEOUT_MS) {
            _state       = NavState::IDLE;
            cmd.state    = _state;
            cmd.buzzerOn = (nowMs < _beepUntilMs);
            return cmd;
        } else {
            bool spinLeft  = (_lastKnownError >= 0);
            cmd.leftSpeed  = spinLeft ? -DriveConfig::SPIN_SPEED :  DriveConfig::SPIN_SPEED;
            cmd.rightSpeed = spinLeft ?  DriveConfig::SPIN_SPEED : -DriveConfig::SPIN_SPEED;
            cmd.brake      = false;
            cmd.state      = _state;
            cmd.buzzerOn   = (nowMs < _beepUntilMs);
            return cmd;
        }
    }

    // ------------------------------------------------------------------------
    // 5. TRACKING: Vault Lock + Intersection Blindness + PD Steering
    // ------------------------------------------------------------------------
    if (_postTurnStopAtMs != 0 && nowMs >= _postTurnStopAtMs) {
        _postTurnStopAtMs = 0;
        _holdOffLineAtMs  = 0;
        _beepUntilMs      = nowMs + 100;
        _state            = NavState::HOLD_STOP;
        cmd.state         = _state;
        cmd.buzzerOn      = true;
        return cmd;
    }

    if (reading.activeCount > 0) {
        if (reading.activeCount >= NavConfig::CHECKPOINT_SENSORS) {
            _beepUntilMs = nowMs + NavConfig::CHECKPOINT_BEEP_MS;
        }

        // The Vault: Left-First bias lock on >= 3 side sensors
        if (_lockedTurn == TurnDir::NONE) {
            if (reading.leftActive >= NavConfig::TURN_SENSOR_THRESHOLD) {
                _lockedTurn  = TurnDir::LEFT;
                _beepUntilMs = nowMs + 50;
            } else if (reading.rightActive >= NavConfig::TURN_SENSOR_THRESHOLD) {
                _lockedTurn  = TurnDir::RIGHT;
                _beepUntilMs = nowMs + 50;
            }
        }

        if (reading.error != 0) {
            _lastKnownError = reading.error;
        }

        // Intersection Blindness: drive straight across junction while locked
        int16_t pdError = (_lockedTurn != TurnDir::NONE) ? 0 : reading.error;
        int16_t corr    = _pid.compute(pdError);

        // Edge Assist: when center loses the line and outer sensors (D7/D8 or D1/D2) trigger,
        // reverse the inner wheel strongly instead of letting steady-state P stall near 0 PWM
        if (_lockedTurn == TurnDir::NONE &&
            !reading.centerActive &&
            abs(reading.error) >= DriveConfig::EDGE_ASSIST_ERROR_MIN) {
            bool turnLeft = (reading.error > 0);
            cmd.pdError    = pdError;
            cmd.correction = corr;
            cmd.leftSpeed  = turnLeft ? DriveConfig::EDGE_INNER_REV_SPEED : DriveConfig::EDGE_OUTER_FWD_SPEED;
            cmd.rightSpeed = turnLeft ? DriveConfig::EDGE_OUTER_FWD_SPEED : DriveConfig::EDGE_INNER_REV_SPEED;
            cmd.brake      = false;
        } else {
            cmd.pdError    = pdError;
            cmd.correction = corr;
            cmd.leftSpeed  = DriveConfig::BASE_SPEED - corr;
            cmd.rightSpeed = DriveConfig::BASE_SPEED + corr;
            cmd.brake      = false;
        }
    } else {
        // Active sensors dropped to 0 ("Wait for White")
        if (_lockedTurn != TurnDir::NONE) {
            _turnStartedAtMs = nowMs;
            _state           = NavState::TURNING_90;
            applyTurnCommand(cmd, _lockedTurn == TurnDir::LEFT);
        } else if (NavConfig::TANK_SPIN_ON_LINE_LOSS) {
            _lineLostAtMs = nowMs;
            _state        = NavState::RECOVERING;
            bool spinLeft = (_lastKnownError >= 0);
            cmd.leftSpeed  = spinLeft ? -DriveConfig::SPIN_SPEED :  DriveConfig::SPIN_SPEED;
            cmd.rightSpeed = spinLeft ?  DriveConfig::SPIN_SPEED : -DriveConfig::SPIN_SPEED;
            cmd.brake      = false;
        } else {
            // Tank spins disabled on non-90° loss: brake cleanly to IDLE
            _state = NavState::IDLE;
        }
    }

    cmd.state    = _state;
    cmd.buzzerOn = (nowMs < _beepUntilMs);
    return cmd;
}
