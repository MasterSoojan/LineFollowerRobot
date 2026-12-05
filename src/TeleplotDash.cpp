/**
 * TeleplotDash.cpp
 * Lock-protected Core 1 -> Core 0 snapshot transfer and Teleplot formatting.
 */

#include "TeleplotDash.h"

namespace {
    portMUX_TYPE telemetryMux = portMUX_INITIALIZER_UNLOCKED;
    TelemetrySnapshot latestSnap = {};
}

void TeleplotDash::publish(const TelemetrySnapshot& snap) {
    portENTER_CRITICAL(&telemetryMux);
    latestSnap = snap;
    portEXIT_CRITICAL(&telemetryMux);
}

TelemetrySnapshot TeleplotDash::readSnapshot() {
    TelemetrySnapshot copy;
    portENTER_CRITICAL(&telemetryMux);
    copy = latestSnap;
    portEXIT_CRITICAL(&telemetryMux);
    return copy;
}

void TeleplotDash::stream(const TelemetrySnapshot& snap) {
    Serial.printf(">error:%d\n>correction:%d\n>leftPWM:%d\n>rightPWM:%d\n>active:%u\n>loopHz:%u\n>state:%u\n",
                  snap.error,
                  snap.correction,
                  snap.leftSpeed,
                  snap.rightSpeed,
                  snap.activeSensors,
                  snap.loopHz,
                  static_cast<uint8_t>(snap.state));
}
