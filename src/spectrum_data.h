#pragma once
#include <stdint.h>
#include "radio_fft.h"
namespace Spectrum {
constexpr int points=151;
struct Range {
  int first,step;
  int at(int i) const {return first+step*i;}
  int index(int k) const {
    int i=(k-first+step/2)/step;
    return i<0?0:i>=points?points-1:i;
  }
  void set(int centre,int low,int high,int spacing) {
    step=spacing;
    if((points-1)*step>high-low) step=(high-low)/(points-1);
    if(step<1) step=1;
    first=centre-(points/2)*step;
    if(at(points-1)>high) first=high-step*(points-1);
    if(first<low) first=low;
  }
};
struct Mpx {
  int8_t samples[512];
  float re[512],im[512];
  uint8_t level[points];
  void compute(uint32_t rate) {
    float mean=0;
    for(auto x:samples) mean+=x;
    mean/=512;
    for(int i=0;i<512;i++) {
      re[i]=(samples[i]-mean)*(.5f-.5f*cosf(6.2831853f*i/511));
      im[i]=0;
    }
    Fft(re,im,512);
    for(int i=0;i<points;i++) {
      // 500 Hz per column, 0 to 75 kHz. Fixed scale, -70 to 0 dBFS.
      int bin=(i*500*512+rate/2)/rate;
      float power=re[bin]*re[bin]+im[bin]*im[bin];
      int v=int(70+10*log10f((1+power)/(16384.f*16384.f)));
      level[i]=v<0?0:v>70?70:v;
    }
  }
};
}
