/**
 * SensorArray.cpp
 * Implementation of 8-channel IR line sensor acquisition.
 */

#include "SensorArray.h"
#include "RobotConfig.h"

void SensorArray::init() {
    for (uint8_t i = 0; i < SensorConfig::NUM_SENSORS; i++) {
        pinMode(SensorConfig::PINS[i], INPUT);
    }
}

SensorReading SensorArray::read() const {
    SensorReading reading = {0, 0, 0, 0, false, 0};

    for (uint8_t i = 0; i < SensorConfig::NUM_SENSORS; i++) {
        if (digitalRead(SensorConfig::PINS[i]) == SensorConfig::LINE_DETECTED) {
            reading.mask |= (1U << i);
            reading.error += SensorConfig::WEIGHTS[i];
            reading.activeCount++;

            if (i < 4) {
                reading.rightActive++;
            } else {
                reading.leftActive++;
            }

            if (i == 3 || i == 4) {
                reading.centerActive = true;
            }
        }
    }

    return reading;
}
