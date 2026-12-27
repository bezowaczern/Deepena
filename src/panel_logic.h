#pragma once
#include <stdint.h>
#include "radio_types.h"

namespace Panel {
constexpr uint8_t bands[]={BAND_LW,BAND_MW,BAND_SW,BAND_FM,BAND_AIR};
constexpr int bandCount=sizeof(bands)/sizeof(*bands);
struct Shortcut { const char *label; int khz; };
constexpr Shortcut shortcuts[]={
  {"160 m",1840},{"80 m",3573},{"60 m",5357},{"40 m",7074},{"30 m",10136},
  {"20 m",14074},{"17 m",18100},{"15 m",21074},{"12 m",24915},{"CB 11 m",27200},
  {"10 m",28074},{"AIR",121500},{"2 m",144174}
};
constexpr int nShort=sizeof(shortcuts)/sizeof(*shortcuts);
inline uint8_t visibleBand(uint8_t b) { return b==BAND_OIRT ? BAND_FM : b; }

enum class ButtonAction { None, Tap, Step, Settings, Stats, Log };
struct ButtonPress {
  int held=0;
  uint32_t started=0;
  bool consumed=false;

  ButtonAction poll(int key,uint32_t now,bool home,bool broadcast) {
    if (!held) {
      held=key;
      started=now;
      consumed=false;
      return ButtonAction::None;
    }
    const int button=held;
    const uint32_t duration=now-started;
    if (!key) held=0;
    if (consumed || duration<20) return ButtonAction::None;
    // Fire once at the threshold, also when the first sample past it is release.
    if (home && duration>=800 && (button==2 || button==3 || (button==1 && broadcast))) {
      consumed=true;
      if (button==1) return ButtonAction::Stats;
      return button==2 ? ButtonAction::Settings : ButtonAction::Step;
    }
    if (key) return ButtonAction::None;
    if (home && button==4 && broadcast && duration>=1000) return ButtonAction::Log;
    return ButtonAction::Tap;
  }
};

// Preserve PE5PVB filter IDs for EEPROM and remote clients.
struct FilterOrder {
  uint8_t id[24];
  int count=0;
  template<class Width> void sort(int first,int n,Width width) {
    count=n;
    for (int i=0;i<n;i++) {
      int pos=i;
      while (pos && width(id[pos-1])>width(first+i)) {
        id[pos]=id[pos-1];
        --pos;
      }
      id[pos]=first+i;
    }
  }
  int index(int filter) const {
    for (int i=0;i<count;i++) if (id[i]==filter) return i;
    return 0;
  }
};

// Short entries are padded with trailing zeros independently for each range.
inline int expand(int raw,int lo,int hi,bool air) {
  if (raw<=0 || raw>hi) return 0;
  int k=raw;
  while (k<lo) k*=10;
  if (air && raw<100000 && k%50==20) k+=5;
  return k<=hi ? k : 0;
}

constexpr int statsPages=7;
inline int scrollOffset(int width,uint32_t elapsed) {
  int overflow=width-316;
  if (overflow<=0) return 0;
  uint32_t t=elapsed%(3400u+overflow*35u);
  if (t<1800) return 0;
  int x=(t-1800)/35;
  return x>overflow ? overflow : x;
}
}

namespace Panel {
struct Cell {
  int x,y,w,h;
  bool contains(int px,int py) const {
    return px>=x && px<x+w && py>=y && py<y+h;
  }
};
// Keep the ranges, HF shortcuts and VHF shortcuts in separate rows.
inline Cell bandCell(int i) {
  if (i<bandCount) {
    const int edges[]={0,56,112,168,254,320};
    return {edges[i],36,edges[i+1]-edges[i],33};
  }
  int j=i-bandCount;
  if (j<11) return {(j%4)*80,71+(j/4)*32,80,32};
  return {(j-11)*160,169,160,33};
}
inline Cell fmFilterCell(int i,int h) {
  // Leave room for the live "Auto (311)" readout in the first column.
  constexpr int edges[]={0,92,168,244,320};
  int col=i%4;
  return {edges[col],36+(i/4)*h,edges[col+1]-edges[col],h};
}
inline Cell afCell(int i,int n) {
  int cols=n<=24 ? 4 : 5;
  int h=n<=24 ? 29 : 18;
  return {(i%cols)*(320/cols),23+(i/cols)*h,320/cols,h};
}
}
