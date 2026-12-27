#pragma once
#include "dial.h"
#include "voice_nr.h"

namespace DialResume {
constexpr uint32_t serialMask=0x0fffffff;
constexpr uint32_t settleMs=3000;
constexpr uint32_t retryMs=60000;

// One native NVS integer per band. The key identifies the band and schema.
// Save the channel number for AIR AM unless tuned directly in 100 Hz steps.
struct Position {
  uint8_t band;
  uint8_t mode;
  uint32_t hz;
  bool direct;
  uint8_t nr;
  bool operator==(const Position &p) const {
    return band==p.band && mode==p.mode && hz==p.hz && direct==p.direct && nr==p.nr;
  }
  bool valid(bool sam,bool tone) const {
    if(nr>VoiceNR::maxLevel || !hz || hz>400000000 || hz%10 || band==BAND_GAP || band>BAND_AIR) return false;
    if(direct && (band!=BAND_AIR || mode!=DEMOD_AM || hz%100)) return false;
    if(band<BAND_GAP) return mode==DEMOD_WFM && hz%1000==0;
    if(!supportsMode(band,mode,sam,tone)) return false;
    if(mode==DEMOD_AM || mode==DEMOD_SAM || mode==DEMOD_WFM ||
       (mode==DEMOD_NFM && band!=BAND_AIR)) return direct || hz%1000==0;
    return true;
  }
  uint64_t pack(uint32_t sequence) const {
    return (uint64_t(sequence)<<36) | (uint64_t(nr)<<32) | 0x80000000u | (uint32_t(direct)<<30)
           | (uint32_t(mode)<<26) | (hz/10);
  }
  static Position unpack(uint8_t b,uint64_t record) {
    return {b,uint8_t((record>>26)&15),uint32_t(record&0x3ffffff)*10,
            bool(record & (1u<<30)),uint8_t((record>>32)&15)};
  }
};
struct Saver {
  Position saved={},pending={};
  uint32_t sequence=0,changed=0;
  bool waiting=false,retrying=false;
  bool newer(uint64_t record) const {
    // Compare 28-bit serials modulo rollover, excluding the four NR bits.
    uint32_t delta=(uint32_t(record>>36)-sequence)&serialMask;
    return (record&0x80000000u) && (!saved.hz || (delta && delta<=serialMask/2));
  }
  void accept(Position p,uint32_t serial) {
    saved=p; sequence=serial; waiting=retrying=false;
  }
  bool due(Position p,uint32_t now,bool blocked) {
    if(blocked || p==saved) {waiting=false;return false;}
    if(!waiting || !(p==pending)) {
      pending=p; changed=now; waiting=true; retrying=false;
    }
    return now-changed >= (retrying?retryMs:settleMs);
  }
  void failed(uint32_t now) {changed=now; retrying=true;}
};
}
