#pragma once
#include "dial.h"

namespace Stations {
constexpr int lowKHz=64000, highKHz=108000;
inline int nextFM(int current,int delta) {
  int next=current+delta;
  return next>highKHz ? lowKHz : next<lowKHz ? highKHz : next;
}
inline int normalFM(int current,int delta,int raster) {
  int next=nextFM(current,delta);
  if (current>=65000 && current<=74000) {
    if (next>74000) return current<74000 ? 74000 : 74000+raster;
    if (next<65000) return current>65000 ? 65000 : 65000-raster;
  } else {
    if (current<65000 && next>=65000 && delta>0) return 65000;
    if (current>74000 && next<=74000 && delta<0) return 74000;
  }
  return next;
}
inline uint8_t broadcastBand(int khz) {
  return khz>=65000 && khz<=74000 ? BAND_OIRT : BAND_FM;
}
inline int category(uint8_t b) {
  switch (b) {
    case BAND_LW: return 0;
    case BAND_MW: return 1;
    case BAND_SW: return 2;
    case BAND_FM: case BAND_OIRT: return 3;
    case BAND_AIR: return 4;
    default: return 5;
  }
}
template<class Preset> uint32_t hz(const Preset &p) {
  if (p.band<BAND_GAP)
    return p.frequency*10000UL+(p.fine<=9 ? p.fine*1000UL : 0);
  return carrierHz(p.frequency,p.fine<100 ? p.fine : 0,
                   p.band==BAND_AIR && p.demod==DEMOD_AM && !p.fine);
}
template<int N> struct Index {
  uint8_t ids[N];
  int size=0,freeSlot=-1;
  template<class Preset> void build(const Preset (&data)[N]) {
    size=0;
    freeSlot=-1;
    for (int i=0;i<N;i++) {
      const auto &p=data[i];
      if (!p.frequency || p.frequency==UINT32_MAX) {
        if (freeSlot<0) freeSlot=i;
        continue;
      }
      int j=size++;
      while (j>0) {
        const auto &q=data[ids[j-1]];
        if (category(q.band)<category(p.band) ||
            (category(q.band)==category(p.band) && hz(q)<=hz(p))) break;
        ids[j]=ids[j-1];
        --j;
      }
      ids[j]=i;
    }
  }
};
}
