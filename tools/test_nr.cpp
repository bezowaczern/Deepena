#include "../src/voice_nr.h"
#include <cassert>
#include <cstdio>
int main() {
  VoiceNR nr;
  int previous=0;
  for(unsigned level=1;level<=9;level++) {
    nr.reset();
    assert(nr.speechLimit(level,2200)<2200);
    assert(nr.speechLimit(level,1000)==1000);
    assert(nr.speechLimit(0,2450)==2450);
    for(int i=0;i<10;i++) nr.step(level,0,3200);
    assert(nr.reduction>previous && nr.limit<3200);
    previous=nr.reduction;
    nr.step(level,1.3f,2450);
    assert(!nr.reduction && nr.limit==2450);
    for(int i=0;i<4;i++) nr.step(level,0,3200);
    assert(!nr.reduction);
    nr.step(level,0,3200);
    assert(nr.reduction==2);
    nr.step(level,0,1350);
    assert(nr.limit==1350);
    nr.step(0,0,0);
    assert(!nr.limit&&!nr.reduction);
  }
  const int oldDepth[]={0,6,10,15},oldCutoff[]={0,2200,1850,1550};
  for(unsigned old=0;old<=3;old++){
    nr.reset();
    for(int i=0;i<10;i++) nr.step(VoiceNR::legacy(old),0,0);
    assert(nr.reduction==oldDepth[old] && nr.limit==oldCutoff[old]);
  }
  assert(nr.limit==1550 && nr.reduction==15);
  // Repeated kHz changes invalidate the noise estimate, even on a loud transient.
  for(int khz=7187;khz>=7180;--khz) {
    for(int tick=0;tick<5;++tick) nr.trackSSB(9,tick,1,200,0,0);
    nr.trackSSB(9,5,0,200,0,0);
    assert(nr.limit==1550 && nr.reduction==15);
  }
  nr.trackSSB(9,6,0,200,100,0);
  assert(!nr.limit&&!nr.reduction);
  nr.step(10,0,0); assert(!nr.reduction && !nr.limit);
  puts("Voice NR OK");
}
