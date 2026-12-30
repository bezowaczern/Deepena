#pragma once
#include <math.h>
#include <stdint.h>

namespace Audio102 {
// The two disabled correction lists retain their zero terminators at DB3
// and DD8. The second coefficient bank occupies idle V102 RDS2 RAM.
constexpr unsigned taps=36, delayBase=0xdb4, bankA=0xdd9, bankB=0x1d61;
constexpr unsigned enable=0xdee, witness=0xded;
constexpr unsigned coeff(unsigned i){return i<18?bankA+i:bankB+i-18;}
static_assert(delayBase+taps==0xdd8 && bankA+18<=witness && bankB+18<0x1d7b,"FIR RAM");
inline int edge(unsigned ssb,unsigned samTenths){
  const int hz[]={0,1500,2100,2700,4000,3000};
  return samTenths?int(samTenths*50):ssb<6?hz[ssb]:0;
}
// Calibrate the half-power point, including window broadening. Even
// symmetry gives a constant delay of 17.5 detector samples.
inline void design(int hz,unsigned fs,int16_t *q){
  constexpr double pi=3.141592653589793;
  double lo=0,hi=hz+1800,c[18],sum=0;
  for(int n=0;n<16;n++){
    double fc=(lo+hi)*.5,gain=0;
    sum=0;
    for(int i=0;i<18;i++){
      double t=i-17.5;
      c[i]=sin(2*pi*fc*t/fs)/t*(.54-.46*cos(2*pi*i/35));
      gain+=c[i]*cos(2*pi*hz*t/fs);
      sum+=c[i];
    }
    if(gain>sum*.70710678118)hi=fc;else lo=fc;
  }
  for(int i=0;i<18;i++)q[i]=q[35-i]=int16_t(lround(16384*c[i]/sum));
}
}
