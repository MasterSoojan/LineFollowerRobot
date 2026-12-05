/**
 * main.cpp - Step 5: Dual-Core FreeRTOS Autonomous Line Follower (StateNavigator)
 * ============================================================================
 * Core 1 (1 kHz Deterministic): SensorArray -> StateNavigator (PD + 90° Vault) -> MCPWM
 * Core 0 (Comms & Telemetry):   WiFiOTA (emergency brake) + WebTelemetry + Teleplot + LED
 * ============================================================================
 */

#include <Arduino.h>
#include "RobotConfig.h"
#include "SensorArray.h"
#include "MotorController.h"
#include "PIDController.h"
#include "StateNavigator.h"
#include "WiFiOTA.h"
#include "TeleplotDash.h"
#include "WebTelemetry.h"

namespace {
    SensorArray     sensors;
    MotorController motors;
    PIDController   pid(PIDConfig::DEFAULT_KP, PIDConfig::DEFAULT_KD, PIDConfig::MAX_CORRECTION);
    StateNavigator  navigator(pid);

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

    uint32_t loopCounter   = 0;
    uint32_t hzWindowStart = micros();
    uint16_t measuredHz    = 1000;

    for (;;) {
        vTaskDelayUntil(&lastWakeTime, period);

        if (!systemArmed || MotorController::isEmergencyStopped() || WiFiOTA::isUpdating()) {
            motors.brake();
            digitalWrite(IndicatorPins::BUZZER, LOW);
            continue;
        }

        SensorReading reading = sensors.read();
        DriveCommand  cmd     = navigator.step(reading, millis());

        if (cmd.brake) {
            motors.brake();
        } else {
            motors.setSpeeds(cmd.leftSpeed, cmd.rightSpeed);
        }

        digitalWrite(IndicatorPins::BUZZER, cmd.buzzerOn ? HIGH : LOW);

        loopCounter++;
        uint32_t nowUs = micros();
        if (nowUs - hzWindowStart >= 1000000UL) {
            measuredHz    = static_cast<uint16_t>((loopCounter * 1000000ULL) / (nowUs - hzWindowStart));
            loopCounter   = 0;
            hzWindowStart = nowUs;
        }

        TelemetrySnapshot snap = {
            cmd.pdError,
            cmd.correction,
            cmd.leftSpeed,
            cmd.rightSpeed,
            reading.activeCount,
            reading.mask,
            measuredHz,
            cmd.state,
            cmd.buzzerOn
        };
        TeleplotDash::publish(snap);
    }
}

// ============================================================================
// CORE 0: WI-FI, OTA, WEB DASHBOARD & TELEPLOT STREAMING
// ============================================================================
void commsTask(void* /*pvParameters*/) {
    uint32_t lastTeleplotMs = 0;
    uint32_t heartbeatStart = 0;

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

            if (snap.state == NavState::TRACKING) {
                digitalWrite(IndicatorPins::STATUS_LED, HIGH);
            } else if (snap.state == NavState::TURNING_90 || snap.state == NavState::RECOVERING) {
                digitalWrite(IndicatorPins::STATUS_LED, ((now / 100) % 2 == 0) ? HIGH : LOW);
            } else if (snap.state == NavState::HOLD_STOP) {
                // Double-pulse pattern to show post-90° hold
                uint32_t phase = now % 1000;
                bool on = (phase < 80) || (phase >= 160 && phase < 240);
                digitalWrite(IndicatorPins::STATUS_LED, on ? HIGH : LOW);
            } else {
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
    Serial.println("  ESP32 LINE FOLLOWER - STEP 5: STATE NAVIGATOR");
    Serial.printf("  Kp=%.2f | Kd=%.2f | Base=%d | 90Stop=%lums | Tank90=%s\n",
                  PIDConfig::DEFAULT_KP,
                  PIDConfig::DEFAULT_KD,
                  DriveConfig::BASE_SPEED,
                  static_cast<unsigned long>(NavConfig::STOP_AFTER_90_TURN_MS),
                  NavConfig::USE_TANK_SPIN_FOR_90 ? "ON" : "OFF (Pivot)");
    Serial.println("==================================================");

    WiFiOTA::init(MotorController::emergencyStop);

    countdownBeep(3);
    navigator.reset();
    systemArmed = true;
    Serial.println("[System] Armed! Place robot on the track.");

    xTaskCreatePinnedToCore(controlTask, "ControlLoop", 4096, nullptr, 5, nullptr, 1);
    xTaskCreatePinnedToCore(commsTask,   "CommsOTA",    8192, nullptr, 1, nullptr, 0);
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
