#pragma once
// Stable IDs shared with PE5PVB EEPROM, the panel and the HTTP API.
enum RADIO_BAND {
  BAND_OIRT = 0, BAND_FM, BAND_GAP, BAND_LW, BAND_MW, BAND_SW, BAND_AIR
};
enum {
  DEMOD_AM, DEMOD_USB, DEMOD_LSB, DEMOD_NFM, DEMOD_CW,
  DEMOD_RTTY, DEMOD_SAM, DEMOD_WFM, DEMOD_PSK, DEMOD_FT, DEMOD_FT4, DEMOD_FT2
};
inline bool isFTMode(int id) { return id>=DEMOD_FT && id<=DEMOD_FT2; }
