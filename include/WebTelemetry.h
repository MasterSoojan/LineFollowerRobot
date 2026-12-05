/**
 * WebTelemetry.h
 * Core 0 wireless Web Dashboard for live sensors, PD correction, and motor PWM.
 */

#pragma once

#include <Arduino.h>
#include "TeleplotDash.h"

class WebTelemetry {
public:
    static void handle(const TelemetrySnapshot& snap);
};
