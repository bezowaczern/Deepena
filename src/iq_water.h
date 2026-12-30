#pragma once
#include "iq_probe.h"
#include <string.h>
namespace IqWater {
constexpr unsigned n=128;
constexpr unsigned widths[]={0,500,1000,1500,2000,2500,3000,6000,10000,17000};
constexpr unsigned choices=sizeof(widths)/sizeof(widths[0]);
inline unsigned safeWidth(unsigned hz,unsigned limit){
  // Full complex span. Leave 40 Hz per edge at the slower cadence.
  if(hz<=80)return 0;
  unsigned w=(hz-80)/20*20;
  return limit && w>limit?limit:w;
}
constexpr unsigned extraUs=14;
struct Spectrum {
  unsigned rate=0, gap=0, rejected=0, comparisons=0, suspect=0;
  bool alias=false;
  int peakHz=0,aliasHz=0;
  unsigned gaps=0,slow=0,flat=0,skipped=0,timeouts=0;
  unsigned candidate=0,width=0,previousRate=0,previousEnd=0,stable=0,otherRate=0;
  int previousHz=0;
  float previous[n]={},previousPower=0;
  bool previousStrong=false,previousControl=false,ready=false;
  bool reject(){
    ++rejected;
    ready=false;
    stable=previousRate=0;
    return false;
  }
  // Alternate observation and validation. Publish only the common part
  // of two fresh spectra with sufficiently different sampling rates.
  bool compute(const IqProbe::Sample *a,bool invert,float *re,float *im,uint8_t *row,
               bool control,unsigned limit){
    ready=false;
    unsigned worst=0;
    bool changed=false,signal=false;
    for(unsigned j=0;j<n;j++){
      signal|=a[j].amplitude!=0 && a[j].amplitude!=65535;
      changed|=a[j].phase!=a[0].phase;
      if(j){
        unsigned dt=a[j].us-a[j-1].us;
        if(!dt || dt>750){++gaps;return reject();}
        if(dt>worst)worst=dt;
      }
    }
    const unsigned duration=a[n-1].us-a[0].us;
    const unsigned hz=(n-1)*1000000u/duration;
    if(!changed || !signal){++flat;return reject();}
    if(hz<2400 || hz>6000){++slow;return reject();}
    unsigned cap=safeWidth(hz,limit);
    // Keep a common grid. Grow to the minimum of twelve better windows,
    // never to the faster cadence alone. A scale change needs a fresh pair.
    if(!width || cap<width){
      width=cap;
      stable=previousRate=0;
    }else if(cap==width)stable=0;
    else{
      if(!stable || cap<candidate)candidate=cap;
      if(++stable>=12){
        width=candidate;
        stable=previousRate=0;
      }
    }
    rate=hz;gap=worst;
    memset(re,0,n*sizeof(float));
    memset(im,0,n*sizeof(float));
    // Nonuniform DFT on a common detector grid. Avoid the edge
    // attenuation of linear interpolation close to the Nyquist limit.
    constexpr float tau=6.28318530718f;
    float total=0;
    for(unsigned j=0;j<n;j++){
      float t=float(a[j].us-a[0].us);
      float w=.5f-.5f*cosf(tau*t/duration);
      float mag=w*a[j].amplitude;
      float phase=(invert?-1.f:1.f)*a[j].phaseRadians()+tau*.0000005f*width*t;
      float r=mag*cosf(phase),i=mag*sinf(phase);
      float step=-tau*.000001f*width*t/n,c=cosf(step),s=sinf(step);
      total+=mag*mag;
      for(unsigned k=0;k<n;k++){
        re[k]+=r;im[k]+=i;
        float next=r*c-i*s;
        i=r*s+i*c;r=next;
      }
    }
    unsigned best=0;
    for(unsigned k=0;k<n;k++){
      re[k]=re[k]*re[k]+im[k]*im[k];
      if(re[k]>re[best])best=k;
    }
    float power=re[best];
    peakHz=lroundf(float(width)*best/n)-int(width/2);
    bool strong=power>.08f*n*total && power>1;
    int dr=abs(int(hz)-int(previousRate));
    if(previousRate && previousControl!=control && dr>=95 &&
       uint32_t(a[0].us-previousEnd)<220000u){
      ++comparisons;
      otherRate=previousRate;
      const int df=abs(peakHz-previousHz);
      alias=strong && previousStrong && abs(df-dr)<=45;
      if(alias){
        ++suspect;
        aliasHz=hz>previousRate?peakHz:previousHz;
      }
      // Reference the unsuppressed power so an isolated image cannot
      // turn back into a full-brightness line after normalization.
      float top=fmaxf(55,10*log10f(1+fmaxf(power,previousPower)));
      for(unsigned k=0;k<n;k++){
        float lo=fminf(re[k],previous[k]),hi=fmaxf(re[k],previous[k]);
        // Penalize bins differing by more than 10 dB across cadences.
        float common=lo*fminf(1.f,10*lo/(1+hi));
        float level=255+5*(10*log10f(1+common)-top);
        row[k]=uint8_t(fminf(255,fmaxf(0,level)));
      }
      ready=true;
    }else ++skipped;
    memcpy(previous,re,sizeof(previous));
    previousPower=power;previousStrong=strong;previousRate=hz;
    previousHz=peakHz;previousControl=control;previousEnd=a[n-1].us;
    return true;
  }
};
}
