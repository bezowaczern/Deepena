#pragma once
#include <Arduino.h>
#define FREQ_INPUT_BANDS 6
extern const byte freqInputBands[FREQ_INPUT_BANDS];
bool AirBandAvailable();
bool BandSelectable(byte b);
