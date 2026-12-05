/**
 * StateNavigator.h
 * Non-blocking line tracking, 90-degree Vault turn engine, and checkpoint state machine.
 */

#pragma once

#include <Arduino.h>
#include "SensorArray.h"
#include "PIDController.h"
#include "TeleplotDash.h"

enum class TurnDir : uint8_t {
    NONE  = 0,
    LEFT  = 1,
    RIGHT = 2
};

struct DriveCommand {
    int16_t  leftSpeed;
    int16_t  rightSpeed;
    int16_t  pdError;
    int16_t  correction;
    bool     brake;
    bool     buzzerOn;
    NavState state;
};

class StateNavigator {
public:
    explicit StateNavigator(PIDController& pid);

    DriveCommand step(const SensorReading& reading, uint32_t nowMs);
    void reset();

private:
    static void applyTurnCommand(DriveCommand& cmd, bool turnLeft);

    PIDController& _pid;
    NavState _state           = NavState::IDLE;
    TurnDir  _lockedTurn      = TurnDir::NONE;
    int16_t  _lastKnownError  = 0;
    uint32_t _lineLostAtMs    = 0;
    uint32_t _turnStartedAtMs = 0;
    uint32_t _postTurnStopAtMs = 0;
    uint32_t _holdOffLineAtMs = 0;
    uint32_t _beepUntilMs     = 0;
};
