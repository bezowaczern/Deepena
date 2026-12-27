#pragma once
#include <stdint.h>
#include <stdio.h>
#include "radio_types.h"

// MHz with a fixed 10 Hz least significant digit. No float rounding.
inline void formatDial(char (&out)[16], uint32_t hz) {
  snprintf(out,sizeof(out),"%lu.%05lu",(unsigned long)(hz/1000000),(unsigned long)(hz/10%100000));
}

// CW, RTTY and PSK31 all use SetFreqFine and the patch tone filter.
// The VHF variant combines PATCH_AIR with PATCH_SSB.
inline bool supportsMode(uint8_t b, uint8_t mode, bool sam, bool tone) {
  if (b<=BAND_GAP || b>BAND_AIR) return false;
  switch(mode) {
    case DEMOD_AM: case DEMOD_USB: case DEMOD_LSB: case DEMOD_NFM: return true;
    case DEMOD_SAM: return sam;
    case DEMOD_CW: case DEMOD_RTTY: case DEMOD_PSK: return tone;
    case DEMOD_FT: case DEMOD_FT4: case DEMOD_FT2: return tone && (b==BAND_SW || b==BAND_AIR);
    case DEMOD_WFM: return b==BAND_AIR;
    default: return false;
  }
}

// SetFreqAIR stores the 8.33 kHz channel names as 8 and 17 kHz.
// Use the actual 100 Hz synthesizer setting for the readout.
inline uint32_t carrierHz(uint32_t khz, uint8_t tens, bool airAM) {
  if (airAM && khz%25==8) return khz*1000UL+300;
  if (airAM && khz%25==17) return khz*1000UL-300;
  return khz*1000UL+tens*10UL;
}

// Centre the USB passband 1.5 kHz above the dial. Fine tuning uses the
// oscillator for the remaining +/-50 Hz between VHF synthesizer steps.
inline int32_t vhfUsbCentre(int32_t stationHz) {
  return ((stationHz+1550)/100)*100;
}
