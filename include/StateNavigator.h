/**
 * StateNavigator.h
 * Non-blocking line tracking, 90-degree Vault turn engine, and checkpoint state machine.
 */

#pragma once

#include <Arduino.h>
#include "SensorArray.h"
#include "PIDController.h"
#include "TeleplotDash.h"

/** High-level turn commitment latched before entering a 90-degree intersection. */
enum class TurnDir : uint8_t {
    NONE  = 0,
    LEFT  = 1,
    RIGHT = 2
};

/** Single-tick motor, telemetry, and buzzer output produced by StateNavigator::step(). */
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

    /** Advance navigation state machine by one 1 kHz control tick. */
    DriveCommand step(const SensorReading& reading, uint32_t nowMs);

    /** Return to IDLE and clear any latched turn lock or post-turn timers. */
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
