#include <random>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include "../src/psk_packet.h"
using std::min;
using std::max;
using byte=uint8_t;
#define PROGMEM
#define pgm_read_byte(a) (*(a))
#define CW_MARKS 12
#define PI 3.141592653589793
#define constrain(v,a,b) std::max(a,std::min(b,v))
struct ToneSample { uint32_t t; int16_t i,q; };
static char side[4][13];
static std::string center;
static void add(char c) { center+=c; }
#include "../src/cw_tracks.h"

int main() {
  SpotPacket packet(1,2,3,"SQ5NO","KO02","Deepena");
  packet.add("K1ABC",14075000,"FN42",1234);
  assert(packet.finish());
  auto u16=[&](int i){return packet.data[i]*256+packet.data[i+1];};
  assert(u16(0)==10 && u16(2)==packet.size && u16(18)==36 && u16(54)==52);
  assert(u16(104)==0x9992 && u16(106)==24 && u16(128)==0x9993 && u16(130)==28);
  assert(packet.data[132]==5 && packet.data[146]==1 && packet.data[147]==4);
  for(const char *mode:{"FT4","FT2"}) {
    SpotPacket ft(1,2,3,"SQ5NO","KO02","Deepena");
    ft.add("K1ABC",14075000,"FN42",1234,mode);
    assert(ft.finish() && !memcmp(ft.data+143,mode,3));
  }
  for(int dot:{36,50,65}) {
    cwReset(); center.clear();
    ToneSample prev={};
    // Simultaneous A (.-) on centre and N (-.) at +100 Hz with fading.
    for(int ms=0;ms<dot*16;ms++) {
      int t=ms/dot;
      double phase=2*PI*ms/10;
      double a=(t==3 || (t>=5 && t<8)) ? 800+230*sin(ms*.02):0;
      double b=((t>=3 && t<6) || t==7) ? 540:0;
      ToneSample s={uint32_t(ms*1000),int16_t(a+b*cos(phase)+13*sin(ms)),int16_t(b*sin(phase)+11*cos(ms))};
      for(int id=0;id<5;id++) cwSample(s,prev,false,id);
      prev=s;
    }
    printf("%d ms [%s] [%s]\n",dot,center.c_str(),side[1]);
    assert(center.find('A')!=std::string::npos && strchr(side[1],'N'));
  }

  // Noise at two levels, including isolated impulses, on all five channels.
  std::mt19937 rng(38);
  std::normal_distribution<float> noise;
  for(int amplitude:{60,280}) {
    cwReset(); center.clear();
    ToneSample prev={};
    for(int ms=0;ms<30000;ms++) {
      int spike=ms%1193==0?amplitude*9:0;
      ToneSample s={uint32_t(ms*1000),int16_t(amplitude*noise(rng)+spike),int16_t(amplitude*noise(rng))};
      for(int id=0;id<5;id++) cwSample(s,prev,false,id);
      prev=s;
    }
    assert(center.empty());
    for(auto &line:side) assert(!line[0]);
    printf("Noise %d: [%s] [%s] [%s] [%s] [%s]\n",amplitude,center.c_str(),side[0],side[1],side[2],side[3]);
  }
  cwReset(); center.clear();
  ToneSample prev={};
  // Weak A, with a brief fade in the middle of the dash.
  for(int ms=0;ms<950;ms++) {
    int a=(ms>=250&&ms<300)||(ms>=350&&ms<500) ? 135 : 0;
    if(ms>=410&&ms<420) a=30;
    ToneSample s={uint32_t(ms*1000),int16_t(a+95*noise(rng)),int16_t(95*noise(rng))};
    cwSample(s,prev,false,0);
    prev=s;
  }
  assert(center=="A ");
  printf("Weak [%s]\n",center.c_str());
}
