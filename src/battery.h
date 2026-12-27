#pragma once
#include <stdint.h>

namespace Battery {
constexpr uint32_t interval=60000;
struct Timer {
  uint32_t last=0;
  uint8_t attempts=0;
  bool due(uint32_t now,bool missing=false) const {
    return now-last>=(missing && attempts<3?3000u:interval);
  }
  void restart(uint32_t now) {last=now;if(attempts<3) ++attempts;}
};
// Approximation for a single Li-ion cell under receiver load.
inline int percent(int mv) {
  static const int points[][2]={{3000,0},{3300,5},{3500,10},{3650,20},{3730,35},
    {3800,50},{3870,65},{3970,80},{4080,90},{4200,100}};
  if(mv<=points[0][0]) return 0;
  for(unsigned i=1;i<sizeof(points)/sizeof(points[0]);i++) {
    auto &a=points[i-1]; auto &b=points[i];
    int span=b[0]-a[0];
    if(mv<=b[0]) return a[1]+((mv-a[0])*(b[1]-a[1])+span/2)/span;
  }
  return 100;
}

struct Gauge {
  int mv=0,level=-1,baseline=0;
  uint32_t stamp=0,window=0;
  bool missed=false,rising=false;
  bool settling=true;
  uint32_t first=0;
  bool stale(uint32_t now) const {return missed || now-stamp>interval+10000;}
  bool sample(int *values,int n,uint32_t now) {
    int valid=0;
    for(int i=0;i<n;++i) {
      int v=values[i];
      if(v<2000 || v>4600) continue;
      int j=valid++;
      while(j && values[j-1]>v) {values[j]=values[j-1];--j;}
      values[j]=v;
    }
    if(valid<4) {missed=true;rising=false;return false;}
    int raw=(values[(valid-1)/2]+values[valid/2])/2;
    if(!mv) first=now;
    // Do not re-enter startup on millis() rollover. A low first reading
    // must not cap recovery at one percentage point per minute.
    if(now-first>3*interval+5000) settling=false;
    const bool correcting=settling && (now-first<3000 || raw-mv>=20 ||
                                      (raw>mv && percent(raw)-level>=5));
    if(!mv || correcting || now-stamp>2*interval+10000) {
      mv=baseline=raw;
      level=percent(mv);
      window=now;
      rising=false;
    } else {
      // The one-minute cadence already suppresses short transients.
      // Keep faster smoothing for closely spaced manual checks.
      mv=now-stamp>=interval ? (mv+3*raw+2)/4 : (2*mv+raw+1)/3;
      // A charger or a change in load can lift terminal voltage abruptly.
      // Limit upward jumps and suppress one-point oscillations.
      if(now-window>=interval) {
        rising=mv-baseline>=8;
        baseline=mv;
        window=now;
      }
      int target=percent(mv);
      if(target>level && (target-level>=2 || rising || target==100)) ++level;
      if(target<level && (level-target>=2 || !target)) level=target;
      if(mv<baseline-8) rising=false;
    }
    missed=false;stamp=now;
    return true;
  }
};
}
