#include "../src/ft_receiver.h"
#include "../src/ftx/encode.h"
#include "../src/ft_panel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

static int mask;
static void check(const ft::Report &r) {
  int which=!strcmp(r.message,"CQ SQ5NO KO02")?0:1;
  assert(!which || !strcmp(r.message,"CQ K1ABC FN42"));
  assert(abs(r.hz-(which?1750:625))<=42);
  mask|=1<<which;
  printf(" %d:%d",which,r.snr);
}

static int mix(ft::Mode mode,int rate,int strong,int weak) {
  ft::Receiver rx(mode);
  assert(rx.ready());
  uint8_t tones[2][105];
  int symbol=mode==ft::FT8?160000:mode==ft::FT4?48000:24000;
  int length=mode==ft::FT8?79:105;
  double phase[2]={},amp[2];
  for(int i=0;i<2;i++) {
    ftx_message_t msg;
    assert(ftx_message_encode(&msg,nullptr,i?"CQ K1ABC FN42":"CQ SQ5NO KO02")==FTX_MESSAGE_RC_OK);
    if(mode==ft::FT8) ft8_encode(msg.payload,tones[i]);
    else ft4_encode(msg.payload,tones[i]);
    amp[i]=900*sqrt(2*2500./3000)*pow(10.,(i?weak:strong)/20.);
  }
  printf("FT%d %d/s %+d/%d:",8>>mode,rate,strong,weak);
  mask=0;
  std::mt19937 rng(42);
  // Independent sample noise, nominal 3 kHz power, SNR referred to 2500 Hz.
  // High-rate input is a DSP stress test, not a DP-666 capture.
  std::normal_distribution<double> noise(0,900);
  int last=0;
  for(int t=0;t<(15000000>>mode);t+=(800000+rng()%400001)/rate) {
    double y=noise(rng);
    int us=t-500000;
    if(us>=0 && us<symbol*length) for(int i=0;i<2;i++) {
      phase[i]+=6.283185307*(t-last)*((i?1750:625)*1e-6+double(tones[i][us/symbol])/symbol);
      y+=amp[i]*sin(phase[i]);
    }
    assert(fabs(y)<32767);
    rx.sample(t,lround(y),check);
    last=t;
  }
  puts("");
  return mask;
}
int main() {
  for(int khz:{1800,3500,5250,7000,10100,14000,18068,21000,24890,28000,144000})
    for(unsigned m=0;m<3;m++) assert(FT::bandKey(FT::presetHz(khz*1000,m))==khz);
  assert(FT::presetHz(7100000,1)==7047500);
  assert(FT::presetHz(144300000,0)==144174000);
  assert(!FT::presetHz(27000000,1) && !FT::presetHz(7100000,3));
  for(auto mode:{ft::FT8,ft::FT4,ft::FT2})
    for(int strong:{10,20}) {
      int weak=mode==ft::FT8?-12:mode==ft::FT4?-6:0;
      assert(mix(mode,1600,strong,weak)==3);
      assert(mix(mode,1600,strong,-20)&1);
      int both=mix(mode,9600,strong,-20);
      assert(both&1);
      if(mode==ft::FT8) assert(both==3);
    }
}
