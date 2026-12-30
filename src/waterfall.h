#pragma once
#include "tone_sample.h"
#include "iq_water.h"
#include "radio_fft.h"
#include <string.h>
namespace Water {
constexpr int N=128,H=47;
struct History {
  uint8_t rows[H][N]={};
  unsigned serial=0;
  uint8_t *next(){return rows[serial++%H];}
  const uint8_t *line(int age) const {return rows[(serial+H-1-age)%H];}
};
struct Analyzer {
  History history;
  IqWater::Spectrum iq;
  // One uniformly sampled DSP burst per row. No decimation or splicing.
  // Evaluate the requested part of the spectrum directly, even on zoom.
  bool burst(const IqProbe::Sample *data,bool invert,unsigned fs,unsigned limit){
    if(fs!=40625 && fs!=42188)return iq.reject();
    unsigned width=(fs*4/5)/100*100;
    if(limit && limit<width)width=limit;
    if(!width)return iq.reject();
    if(span!=width/2 || rate!=fs){memset(history.rows,0,sizeof(history.rows));history.serial=0;}
    span=width/2;rate=fs;
    constexpr float tau=6.28318530718f;
    memset(re,0,sizeof(re));memset(im,0,sizeof(im));
    for(unsigned j=0;j<IqProbe::burstCount;j++){
      float step=-tau*width*j/(float(fs)*N);
      float phase=(invert?-1.f:1.f)*data[j].phaseRadians()-step*(N/2);
      float mag=data[j].amplitude*(.5f-.5f*cosf(tau*j/(IqProbe::burstCount-1)));
      float r=mag*cosf(phase),i=mag*sinf(phase),c=cosf(step),s=sinf(step);
      for(unsigned k=0;k<N;k++){
        re[k]+=r;im[k]+=i;
        float next=r*c-i*s;
        i=r*s+i*c;r=next;
      }
    }
    float top=55;
    for(unsigned k=0;k<N;k++){
      re[k]=10*log10f(1+re[k]*re[k]+im[k]*im[k]);
      top=fmaxf(top,re[k]);
    }
    auto row=history.next();
    for(unsigned k=0;k<N;k++)row[k]=uint8_t(fmaxf(0,255+5*(re[k]-top)));
    iq.rate=fs;iq.width=width;iq.ready=true;iq.alias=false;
    return true;
  }
  bool wide(const IqProbe::Sample *data,bool invert,bool control,unsigned limit=0){
    static_assert(N==IqWater::n,"IQ window size");
    if(!iq.compute(data,invert,re,im,history.rows[history.serial%H],control,limit))return false;
    if(!iq.ready)return true;
    if(span!=iq.width/2){
      for(int k=0;k<H;k++)if(k!=history.serial%H)memset(history.rows[k],0,N);
    }
    ++history.serial;
    rate=iq.rate;span=iq.width/2;
    return true;
  }
  ToneSample raw[N];
  float re[N],im[N];
  unsigned used=0,rate=0,span=0;
  unsigned wider=0;
  // A dial step invalidates partial samples and the comparison window,
  // but completed rows still represent the history relative to the VFO.
  void retune(){
    used=wider=0;
    iq.previousRate=iq.stable=0;
    iq.ready=iq.alias=false;
  }
  void reset(){
    iq=IqWater::Spectrum{};
    used=rate=span=wider=0;
    memset(history.rows,0,sizeof(history.rows));history.serial=0;
  }
  // Sample times are the midpoints of I2C transactions, not the TEF DSP clock.
  bool push(ToneSample v,bool mirror) {
    if(used && (v.t==raw[used-1].t || v.t-raw[used-1].t>6000)) used=0;
    raw[used++]=v;
    if(used<N) return false;
    used=0;
    uint32_t duration=v.t-raw[0].t;
    if(!duration) return false;
    unsigned hz=uint32_t(N-1)*1000000u/duration;
    if(hz<200 || hz>20000) return false;
    rate=rate?(rate*3+hz)/4:hz;
    // Keep historical columns on a common scale. Never extrapolate past Nyquist.
    unsigned width=(hz>=420?200:90);
    if(width<=span)wider=0;
    if(!span || width<span || (width>span && ++wider>=12)){
      span=width;wider=0;
      memset(history.rows,0,sizeof(history.rows));
      history.serial=0;
    }
    int j=1;
    for(int i=0;i<N;i++) {
      uint32_t t=uint32_t(uint64_t(i)*duration/(N-1));
      while(j<N-1 && raw[j].t-raw[0].t<t) ++j;
      const auto &a=raw[j-1],&b=raw[j];
      float f=float(t-(a.t-raw[0].t))/(b.t-a.t);
      float win=.5f-.5f*cosf(6.283185307f*i/(N-1));
      re[i]=win*(a.i+f*(b.i-a.i));
      im[i]=win*(a.q+f*(b.q-a.q))*(mirror?-1:1);
    }
    Fft(re,im,N);
    float peak=1;
    for(int i=0;i<N;i++) {
      re[i]=10*log10f(1+re[i]*re[i]+im[i]*im[i]);
      if(re[i]>peak) peak=re[i];
    }
    auto row=history.next();
    for(int i=0;i<N;i++) {
      int freq=(2*i-N)*int(span);
      int k=int(lroundf(float(freq)/hz));
      float intensity=255+5*(re[(k+N)%N]-fmaxf(peak,55));
      row[i]=uint8_t(fmaxf(0,fminf(255,intensity)));
    }
    return true;
  }
};
}
