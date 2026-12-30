#pragma once
#include "radio_types.h"
#include <stdint.h>
namespace Steps {
struct List {
  const uint32_t *hz;
  int count;
  int index(uint32_t value)const {
    for(int i=0;i<count;i++) if(value==hz[i])return i;
    return 0;
  }
};
template<int N> inline List list(const uint32_t (&a)[N]) {return {a,N};}
inline List forMode(int band,int mode) {
  static const uint32_t fm[]={0,1000,5000,10000,25000,30000,50000,100000,200000,250000,500000,1000000,5000000,10000000};
  static const uint32_t ssb[]={0,10,20,50,100,200,250,500,1000,2000,5000,10000,25000,50000,100000,1000000};
  static const uint32_t vhf[]={0,100,200,500,1000,2500,5000,10000,12500,15000,20000,25000,50000,100000,1000000};
  static const uint32_t am[]={0,1000,2000,3000,5000,9000,10000,15000,20000,25000,50000,100000,500000,1000000};
  static const uint32_t low[]={0,1000,2000,3000,5000,9000,10000,15000,20000,25000,50000,100000};
  if(band<BAND_GAP || mode==DEMOD_WFM)return list(fm);
  if(band==BAND_AIR && (mode==DEMOD_AM||mode==DEMOD_NFM))return list(vhf);
  if(mode==DEMOD_AM||mode==DEMOD_NFM||mode==DEMOD_SAM)return band<=BAND_MW?list(low):list(am);
  return list(ssb);
}
inline uint32_t move(uint32_t hz,int clicks,uint32_t step,uint32_t lo,uint32_t hi) {
  int64_t next=int64_t(hz)+int64_t(clicks)*step;
  return next<lo?hi:next>hi?lo:uint32_t(next);
}
}
