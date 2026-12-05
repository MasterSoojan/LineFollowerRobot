/**
 * SensorArray.h
 * 8-channel digital IR array driver with bitmasking and weighted error calculation.
 */

#pragma once

#include <Arduino.h>

struct SensorReading {
    uint8_t mask;         // Bit i = 1 when sensor i detects line (0=D1 Right .. 7=D8 Left)
    uint8_t activeCount;  // Total sensors detecting line (0..8)
    uint8_t rightActive;  // Active sensors on right half (D1..D4, indices 0..3)
    uint8_t leftActive;   // Active sensors on left half  (D5..D8, indices 4..7)
    bool centerActive;    // True if D4 (index 3) or D5 (index 4) sees the line
    int16_t error;        // Weighted line position error (-100..+100 typical, <0=right, >0=left)
};

class SensorArray {
public:
    /** Configure all 8 RLS-08 GPIO pins as digital inputs. */
    void init();

    /** Sample D1..D8 (right-to-left) and compute active counts and weighted line error. */
    SensorReading read() const;
};
