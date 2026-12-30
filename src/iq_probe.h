#pragma once
#include <stdint.h>
#include <math.h>

// Diagnostic snapshots of the detector input. Time is the host transaction
// midpoint, not a DSP sample counter. No uniform clock or anti-aliasing implied.
namespace IqProbe {
constexpr unsigned count=256,burstCount=152;
static_assert(burstCount<=count,"DSP export capacity");
struct Sample {
  uint32_t us;
  uint16_t phase,amplitude;
  float phaseRadians()const{return phase*(6.28318530718f/65536.f);}
  int i()const{return lroundf(amplitude*cosf(phaseRadians()));}
  int q()const{return lroundf(amplitude*sinf(phaseRadians()));}
};
enum Result {OK,Unsupported,Bus,Marker,Reference,Duplicate,Static,Timeout,Restore};
inline const char *reason(Result r){
  const char *errors[]={"OK","SSB / V102 / V205","I2C","FA81 marker","FA81 reference",
    "FA81 amplitude mismatch","Constant data","Timeout","FA81 restore"};
  return errors[r];
}
inline Result parse(const uint8_t *b,Sample &s){
  if(b[4]!=0x49 || b[5]!=0x51)return Marker;
  s.phase=(uint16_t(b[0])<<8)|b[1];
  s.amplitude=(uint16_t(b[2])<<8)|b[3];
  return OK;
}
struct Capture {
  Sample data[count];
  unsigned tef=0;
  uint32_t maxGap=0;
  unsigned rate()const{return data[count-1].us?(count-1)*1000000u/data[count-1].us:0;}
  Result check(){
    bool phaseChanged=false,signal=false;
    maxGap=0;
    for(unsigned n=0;n<count;n++){
      auto &v=data[n];
      signal|=v.amplitude!=0 && v.amplitude!=65535;
      phaseChanged|=v.phase!=data[0].phase;
      if(n){
        uint32_t gap=v.us-data[n-1].us;
        if(!gap || gap>50000)return Timeout;
        if(gap>maxGap)maxGap=gap;
      }
    }
    return signal && phaseChanged?OK:Static;
  }
};
}
