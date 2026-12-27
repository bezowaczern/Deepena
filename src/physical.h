#pragma once
#include <stdint.h>
namespace Physical {
enum Source { Menu, Pot, Encoder };
struct Config {
  uint8_t theme=0,source=Menu,level=0,touch=1,reverse=0,swap=0,knob=1;
  uint8_t flip=0,invert=0,direction=0,optical=0;
  bool valid() const {
    return theme<4 && source<=Encoder && level<=100 && touch<=1 && reverse<=1 &&
      swap<=1 && knob<=1 && flip<=1 && invert<=1 && direction<=1 && optical<=1 &&
      !(source==Encoder && touch);
  }
  int threshold(int position) const {
    return position==0?-1000:position==100?920:(position-10)*10;
  }
};
struct Gate {
  bool open=false;
  uint32_t last=0;
  bool pass(int level,int signal,bool stereo,bool fm,uint32_t now,uint32_t hold) {
    if(level==-1000 || level==920) {
      open=false;
      return level==-1000 || (fm && stereo);
    }
    if(signal>=level-(open?30:0)) {last=now;open=true;}
    else if(now-last>=hold) open=false;
    return open;
  }
};
struct Quadrature {
  uint8_t old=0;
  int partial=0;
  inline __attribute__((always_inline)) int step(uint8_t next) {
    uint8_t delta=old^next;
    if(delta==3) partial=0;
    else if(delta) partial+=((old>>1)^(next&1))?1:-1;
    old=next;
    if(partial<4 && partial>-4) return 0;
    int direction=partial>0?1:-1;
    partial=0;
    return direction;
  }
};
}
