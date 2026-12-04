/**
 * main.cpp - Step 3 (Option A): Hardware Motor & Drift Verification
 * ============================================================================
 * Two selectable non-blocking test modes (change ACTIVE_TEST below):
 *
 * 1. TestMode::BENCH_SEQUENCE  (Use FIRST with wheels OFF the floor!)
 *    - Waits 3s (3 countdown beeps), then cycles:
 *      Left Fwd (2s) -> Brake (1s) -> Right Fwd (2s) -> Brake (1s) ->
 *      Both Fwd (2s) -> Brake (1s) -> Both Rev (1.5s) -> Brake (2s)
 *
 * 2. TestMode::FLOOR_DRIFT     (Use SECOND on a clear flat floor!)
 *    - Waits 3s (3 countdown beeps), then drives straight forward at speed 110
 *      for 3.5 seconds using LEFT_CALIBRATION / RIGHT_CALIBRATION, then brakes.
 *      Press EN (Reset) to repeat.
 *
 * WiFiOTA runs continuously in the background; starting an OTA upload triggers
 * an immediate electric short-brake.
 * ============================================================================
 */

#include <Arduino.h>
#include "RobotConfig.h"
#include "WiFiOTA.h"

enum class TestMode {
    BENCH_SEQUENCE,
    FLOOR_DRIFT
};

// >>> SELECT TEST MODE HERE <<<
constexpr TestMode ACTIVE_TEST = TestMode::BENCH_SEQUENCE;

constexpr int16_t BENCH_TEST_SPEED = 150;
constexpr int16_t DRIFT_TEST_SPEED = 110;
constexpr uint32_t DRIFT_RUN_MS    = 3500;

// ============================================================================
// MOTOR DRIVER HELPERS (TB6612FNG)
// ============================================================================
void initMotors() {
    pinMode(MotorPins::LEFT_PWM, OUTPUT);
    pinMode(MotorPins::LEFT_AIN1, OUTPUT);
    pinMode(MotorPins::LEFT_AIN2, OUTPUT);
    pinMode(MotorPins::RIGHT_PWM, OUTPUT);
    pinMode(MotorPins::RIGHT_BIN1, OUTPUT);
    pinMode(MotorPins::RIGHT_BIN2, OUTPUT);

    // Start in active short-brake
    WiFiOTA::emergencyBrake();
    digitalWrite(IndicatorPins::STATUS_LED, LOW);
}

void brakeMotors() {
    digitalWrite(MotorPins::LEFT_AIN1, HIGH);
    digitalWrite(MotorPins::LEFT_AIN2, HIGH);
    digitalWrite(MotorPins::RIGHT_BIN1, HIGH);
    digitalWrite(MotorPins::RIGHT_BIN2, HIGH);
    analogWrite(MotorPins::LEFT_PWM, 0);
    analogWrite(MotorPins::RIGHT_PWM, 0);
}

void setMotorSpeeds(int16_t left, int16_t right, bool applyCalibration = true) {
    if (WiFiOTA::isUpdating()) {
        brakeMotors();
        return;
    }

    if (left == 0 && right == 0) {
        brakeMotors();
        return;
    }

    if (applyCalibration) {
        left  = static_cast<int16_t>(left * DriveConfig::LEFT_CALIBRATION);
        right = static_cast<int16_t>(right * DriveConfig::RIGHT_CALIBRATION);
    }

    // Left motor direction (Forward: AIN1=LOW, AIN2=HIGH)
    if (left > 0) {
        digitalWrite(MotorPins::LEFT_AIN1, LOW);
        digitalWrite(MotorPins::LEFT_AIN2, HIGH);
    } else if (left < 0) {
        digitalWrite(MotorPins::LEFT_AIN1, HIGH);
        digitalWrite(MotorPins::LEFT_AIN2, LOW);
        left = -left;
    } else {
        digitalWrite(MotorPins::LEFT_AIN1, HIGH);
        digitalWrite(MotorPins::LEFT_AIN2, HIGH);
    }

    // Right motor direction (Forward: BIN1=LOW, BIN2=HIGH)
    if (right > 0) {
        digitalWrite(MotorPins::RIGHT_BIN1, LOW);
        digitalWrite(MotorPins::RIGHT_BIN2, HIGH);
    } else if (right < 0) {
        digitalWrite(MotorPins::RIGHT_BIN1, HIGH);
        digitalWrite(MotorPins::RIGHT_BIN2, LOW);
        right = -right;
    } else {
        digitalWrite(MotorPins::RIGHT_BIN1, HIGH);
        digitalWrite(MotorPins::RIGHT_BIN2, HIGH);
    }

    analogWrite(MotorPins::LEFT_PWM,  constrain(left, 0, DriveConfig::MAX_SPEED));
    analogWrite(MotorPins::RIGHT_PWM, constrain(right, 0, DriveConfig::MAX_SPEED));
}

// ============================================================================
// NON-BLOCKING BENCH TEST STATE MACHINE
// ============================================================================
struct BenchStep {
    const char* label;
    int16_t left;
    int16_t right;
    uint32_t durationMs;
    bool ledOn;
};

const BenchStep BENCH_STEPS[] = {
    {"[BENCH] 1/4: LEFT MOTOR FORWARD",   BENCH_TEST_SPEED,  0,                 2000, true},
    {"[BENCH] Brake",                     0,                 0,                 1000, false},
    {"[BENCH] 2/4: RIGHT MOTOR FORWARD",  0,                 BENCH_TEST_SPEED,  2000, true},
    {"[BENCH] Brake",                     0,                 0,                 1000, false},
    {"[BENCH] 3/4: BOTH MOTORS FORWARD",  BENCH_TEST_SPEED,  BENCH_TEST_SPEED,  2000, true},
    {"[BENCH] Brake",                     0,                 0,                 1000, false},
    {"[BENCH] 4/4: BOTH MOTORS REVERSE", -BENCH_TEST_SPEED, -BENCH_TEST_SPEED,  1500, true},
    {"[BENCH] Pause before repeat",       0,                 0,                 2000, false},
};
constexpr size_t NUM_BENCH_STEPS = sizeof(BENCH_STEPS) / sizeof(BENCH_STEPS[0]);

size_t currentBenchIdx = 0;
uint32_t stepStartedAt = 0;
bool stepApplied       = false;

// Floor drift state
enum class DriftState { RUNNING, DONE };
DriftState driftState = DriftState::RUNNING;
uint32_t driftStartedAt = 0;
uint32_t lastHeartbeat  = 0;

void countdownBeep(uint8_t seconds) {
    for (uint8_t i = seconds; i > 0; i--) {
        Serial.printf("[Test] Starting in %u...\n", i);
        digitalWrite(IndicatorPins::STATUS_LED, HIGH);
        digitalWrite(IndicatorPins::BUZZER, HIGH);
        delay(80);
        digitalWrite(IndicatorPins::STATUS_LED, LOW);
        digitalWrite(IndicatorPins::BUZZER, LOW);
        delay(920);
    }
}

void setup() {
    Serial.begin(115200);
    delay(400);

    pinMode(IndicatorPins::STATUS_LED, OUTPUT);
    pinMode(IndicatorPins::BUZZER, OUTPUT);
    digitalWrite(IndicatorPins::STATUS_LED, LOW);
    digitalWrite(IndicatorPins::BUZZER, LOW);

    initMotors();

    Serial.println("\n==================================================");
    Serial.println("  STEP 3 (OPTION A): MOTOR & DRIFT VERIFICATION");
    Serial.printf("  Mode: %s\n",
                  ACTIVE_TEST == TestMode::BENCH_SEQUENCE ? "BENCH_SEQUENCE (Lift wheels!)"
                                                          : "FLOOR_DRIFT (Clear floor!)");
    Serial.println("==================================================");

    WiFiOTA::init();

    // 3-second safety countdown so you can position the robot
    countdownBeep(3);

    stepStartedAt  = millis();
    driftStartedAt = millis();
    stepApplied    = false;

    if (ACTIVE_TEST == TestMode::FLOOR_DRIFT) {
        Serial.printf("[DRIFT] Running straight at speed %d (L=%.2f, R=%.2f) for %.1fs\n",
                      DRIFT_TEST_SPEED,
                      DriveConfig::LEFT_CALIBRATION,
                      DriveConfig::RIGHT_CALIBRATION,
                      DRIFT_RUN_MS / 1000.0f);
        digitalWrite(IndicatorPins::STATUS_LED, HIGH);
        setMotorSpeeds(DRIFT_TEST_SPEED, DRIFT_TEST_SPEED, true);
    }
}

void loop() {
    WiFiOTA::handle();
    if (WiFiOTA::isUpdating()) return;

    uint32_t now = millis();

    if (ACTIVE_TEST == TestMode::BENCH_SEQUENCE) {
        const BenchStep& step = BENCH_STEPS[currentBenchIdx];
        if (!stepApplied) {
            Serial.println(step.label);
            digitalWrite(IndicatorPins::STATUS_LED, step.ledOn ? HIGH : LOW);
            // Raw speeds without calibration during bench polarity check
            setMotorSpeeds(step.left, step.right, false);
            stepApplied = true;
        }

        if (now - stepStartedAt >= step.durationMs) {
            currentBenchIdx = (currentBenchIdx + 1) % NUM_BENCH_STEPS;
            stepStartedAt = now;
            stepApplied = false;
        }
    } else {
        // FLOOR_DRIFT mode
        if (driftState == DriftState::RUNNING && (now - driftStartedAt >= DRIFT_RUN_MS)) {
            brakeMotors();
            digitalWrite(IndicatorPins::STATUS_LED, LOW);
            driftState = DriftState::DONE;
            Serial.println("[DRIFT] Complete — brakes applied. Press EN to repeat.");

            // Completion chirp
            digitalWrite(IndicatorPins::BUZZER, HIGH);
            delay(100);
            digitalWrite(IndicatorPins::BUZZER, LOW);
        } else if (driftState == DriftState::DONE) {
            // Heartbeat pulse while idle waiting for OTA or reset
            uint32_t elapsed = now - lastHeartbeat;
            if (elapsed >= 1000) {
                lastHeartbeat = now;
                digitalWrite(IndicatorPins::STATUS_LED, HIGH);
            } else if (elapsed >= 30) {
                digitalWrite(IndicatorPins::STATUS_LED, LOW);
            }
        }
    }
}
