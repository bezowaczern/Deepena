#pragma once
#include <stdint.h>

// 100 ms control loop. Use an attack/hold/release envelope for the speaker
// and close the audio low pass gradually during low-SNR speech and pauses.
struct VoiceNR {
  static constexpr unsigned maxLevel=9;
  static uint8_t legacy(unsigned level) {return level<=3 ? level*3 : 0;}
  int reduction=0,hold=0,limit=0;
  // Keep a modest speech roll-off even on strong SSB where the gate stays open.
  int speechLimit(unsigned strength,int baseHz) const {
    if(!strength || strength>maxLevel) return baseHz;
    int top=baseHz?baseHz:3200;
    int steady=top-(top-1300)*int(strength)/18;
    if(steady>top) steady=top;
    return reduction && limit && limit<steady ? limit : steady;
  }
  void reset() {reduction=hold=limit=0;}
  // Retuning resets the tuner's AGC estimator. Keep both audio settings
  // until the new channel has settled and there is evidence of voice or noise.
  void trackSSB(unsigned strength,int settled,float carrier,float peak,float noise,int baseHz) {
    if(settled<5 || (noise<=0 && carrier<=.5f)) return;
    step(strength,carrier>.5f?1.f:(peak/noise-1.05f)/.55f,baseHz);
  }
  void step(unsigned strength,float confidence,int baseHz) {
    if(!strength || strength>maxLevel) { reset(); return; }
    const int depth[]={0,2,4,6,7,9,10,12,14,15};
    const int minimum[]={0,2850,2500,2200,2080,1960,1850,1750,1650,1550};
    if(confidence>=1) { hold=4; reduction=0; }
    else if(hold) --hold;
    else {
      if(confidence<0) confidence=0;
      int target=int((1-confidence)*depth[strength]+.5f);
      reduction=target>reduction+2?reduction+2:target;
    }
    // A zero limit denotes the original unrestricted audio path.
    int ceiling=baseHz?baseHz:3200;
    int floor=minimum[strength];
    if(floor>ceiling) floor=ceiling;
    int hz=ceiling-(ceiling-floor)*reduction/depth[strength];
    limit=reduction && hz<ceiling ? hz : baseHz;
  }
};
