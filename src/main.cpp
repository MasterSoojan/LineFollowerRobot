/**
 * main.cpp - Step 4: Dual-Core FreeRTOS Autonomous Oval Line Follower
 * ============================================================================
 * Core 1 (1 kHz Deterministic): SensorArray -> PIDController -> MotorController (MCPWM)
 * Core 0 (Comms & Telemetry):   WiFiOTA (with emergency brake) + TeleplotDash + Status LED
 *
 * Safety Start/Pickup Behavior:
 * - On boot, waits in IDLE (short-braked) until placed onto the black line.
 * - While tracking, brief curve overshoots (< 1.2s) trigger spin recovery.
 * - Picking up the robot (> 1.2s off line) automatically returns to IDLE brake.
 * ============================================================================
 */

#include <Arduino.h>
#include "RobotConfig.h"
#include "SensorArray.h"
#include "MotorController.h"
#include "PIDController.h"
#include "WiFiOTA.h"
#include "TeleplotDash.h"
#include "WebTelemetry.h"

namespace {
    SensorArray     sensors;
    MotorController motors;
    PIDController   pid(PIDConfig::DEFAULT_KP, PIDConfig::DEFAULT_KD, PIDConfig::MAX_CORRECTION);

    volatile bool systemArmed = false;

    void countdownBeep(uint8_t seconds) {
        for (uint8_t i = seconds; i > 0; i--) {
            Serial.printf("[Arming] Ready in %u...\n", i);
            digitalWrite(IndicatorPins::STATUS_LED, HIGH);
            digitalWrite(IndicatorPins::BUZZER, HIGH);
            delay(80);
            digitalWrite(IndicatorPins::STATUS_LED, LOW);
            digitalWrite(IndicatorPins::BUZZER, LOW);
            delay(920);
        }
    }
}

// ============================================================================
// CORE 1: 1 kHz DETERMINISTIC CONTROL LOOP
// ============================================================================
void controlTask(void* /*pvParameters*/) {
    TickType_t lastWakeTime = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(ControlConfig::LOOP_PERIOD_MS);

    NavState state = NavState::IDLE;
    int16_t lastKnownError = 0;
    uint32_t lineLostAtMs  = 0;

    // Loop frequency measurement
    uint32_t loopCounter   = 0;
    uint32_t hzWindowStart = micros();
    uint16_t measuredHz    = 1000;

    for (;;) {
        vTaskDelayUntil(&lastWakeTime, period);

        if (!systemArmed || MotorController::isEmergencyStopped() || WiFiOTA::isUpdating()) {
            motors.brake();
            continue;
        }

        uint32_t nowMs = millis();
        SensorReading reading = sensors.read();

        int16_t correction = 0;
        int16_t leftSpeed  = 0;
        int16_t rightSpeed = 0;

        if (reading.activeCount > 0) {
            if (state != NavState::TRACKING) {
                pid.reset();
                state = NavState::TRACKING;
            }
            lineLostAtMs = 0;

            if (reading.error != 0) {
                lastKnownError = reading.error;
            }

            correction = pid.compute(reading.error);
            leftSpeed  = DriveConfig::BASE_SPEED - correction;
            rightSpeed = DriveConfig::BASE_SPEED + correction;
            motors.setSpeeds(leftSpeed, rightSpeed);
        } else {
            // Line not currently under array
            if (state == NavState::TRACKING) {
                state = NavState::RECOVERING;
                lineLostAtMs = nowMs;
            }

            if (state == NavState::RECOVERING) {
                if (nowMs - lineLostAtMs >= ControlConfig::LINE_LOSS_TIMEOUT_MS) {
                    state = NavState::IDLE;
                    motors.brake();
                    pid.reset();
                } else {
                    bool spinLeft = (lastKnownError >= 0);
                    leftSpeed  = spinLeft ? -DriveConfig::SPIN_SPEED : DriveConfig::SPIN_SPEED;
                    rightSpeed = spinLeft ? DriveConfig::SPIN_SPEED : -DriveConfig::SPIN_SPEED;
                    motors.tankSpin(DriveConfig::SPIN_SPEED, spinLeft);
                }
            } else {
                motors.brake();
            }
        }

        // Update 1-second loop rate diagnostic
        loopCounter++;
        uint32_t nowUs = micros();
        if (nowUs - hzWindowStart >= 1000000UL) {
            measuredHz    = static_cast<uint16_t>((loopCounter * 1000000ULL) / (nowUs - hzWindowStart));
            loopCounter   = 0;
            hzWindowStart = nowUs;
        }

        TelemetrySnapshot snap = {
            reading.error,
            correction,
            leftSpeed,
            rightSpeed,
            reading.activeCount,
            reading.mask,
            measuredHz,
            state
        };
        TeleplotDash::publish(snap);
    }
}

// ============================================================================
// CORE 0: WI-FI, OTA & TELEPLOT STREAMING
// ============================================================================
void commsTask(void* /*pvParameters*/) {
    uint32_t lastTeleplotMs  = 0;
    uint32_t heartbeatStart  = 0;

    for (;;) {
        WiFiOTA::handle();

        if (!WiFiOTA::isUpdating()) {
            uint32_t now = millis();
            TelemetrySnapshot snap = TeleplotDash::readSnapshot();

            WebTelemetry::handle(snap);

            if (now - lastTeleplotMs >= ControlConfig::TELEPLOT_INTERVAL_MS) {
                lastTeleplotMs = now;
                TeleplotDash::stream(snap);
            }

            // Status LED pattern indicates robot state
            if (snap.state == NavState::TRACKING) {
                digitalWrite(IndicatorPins::STATUS_LED, HIGH);
            } else if (snap.state == NavState::RECOVERING) {
                digitalWrite(IndicatorPins::STATUS_LED, ((now / 100) % 2 == 0) ? HIGH : LOW);
            } else {
                // IDLE heartbeat: 30ms blink every 1s
                uint32_t elapsed = now - heartbeatStart;
                if (elapsed >= 1000) {
                    heartbeatStart = now;
                    digitalWrite(IndicatorPins::STATUS_LED, HIGH);
                } else if (elapsed >= 30) {
                    digitalWrite(IndicatorPins::STATUS_LED, LOW);
                }
            }
            vTaskDelay(pdMS_TO_TICKS(5));
        } else {
            // Yield minimally during active OTA transfers so ArduinoOTA runs at full speed
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

// ============================================================================
// ARDUINO ENTRY POINTS
// ============================================================================
void setup() {
    Serial.begin(115200);
    delay(400);

    pinMode(IndicatorPins::STATUS_LED, OUTPUT);
    pinMode(IndicatorPins::BUZZER, OUTPUT);
    digitalWrite(IndicatorPins::STATUS_LED, LOW);
    digitalWrite(IndicatorPins::BUZZER, LOW);

    sensors.init();
    motors.init();

    Serial.println("\n==================================================");
    Serial.println("  ESP32 LINE FOLLOWER - STEP 4: OVAL PD TRACKER");
    Serial.printf("  Kp=%.2f | Kd=%.2f | BaseSpeed=%d | MCPWM=%lu Hz\n",
                  PIDConfig::DEFAULT_KP,
                  PIDConfig::DEFAULT_KD,
                  DriveConfig::BASE_SPEED,
                  static_cast<unsigned long>(MotorConfig::PWM_FREQUENCY_HZ));
    Serial.println("==================================================");

    WiFiOTA::init(MotorController::emergencyStop);

    countdownBeep(3);
    systemArmed = true;
    Serial.println("[System] Armed! Place robot on the black oval line to start.");

    xTaskCreatePinnedToCore(controlTask, "ControlLoop", 4096, nullptr, 5, nullptr, 1);
    xTaskCreatePinnedToCore(commsTask,   "CommsOTA",    4096, nullptr, 1, nullptr, 0);
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
