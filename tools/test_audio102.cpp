#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <algorithm>
#include <complex>
#include <set>
#define PROGMEM
#define pgm_read_byte(p) (*(p))
#include "../src/Tuner_Patch_Lithio_V102_p224.h"
struct PatchWord {uint16_t index; uint8_t data[6];};
struct TunerGuard {};
uint16_t mem[8192];
int fail=-1;
bool running=true;
namespace Dsp102 {
bool active=true;
bool write(unsigned a,uint16_t v){
  assert(a<8192);
  if(int(a)==fail)return false;
  mem[a]=v;
  if(running && a==0xdee && v==1)mem[0xded]=1;
  return true;
}
bool check(unsigned a,uint16_t v){return mem[a]==v;}
}
bool Tuner_Read_Memory_Now(unsigned a,uint16_t &v){v=mem[a];return true;}
#include "../src/audio_loader102.h"
using namespace Audio102;
// Instruction subset model, independent of the window designer. Test the
// actual two MAC loops, pointer increments, signed products and loop bounds.
int run(int sample){
  int r[16]={};r[8]=0x4ff;
  long long acc=0;
  mem[0x4ff]=sample;
  unsigned pc=970,cycles=0;
  while(pc<998){
    assert(++cycles<180);
    const auto &w=audioPatch102[pc-961+3];assert(w.index==pc);
    int a=w.data[0]*256+w.data[1],b=w.data[2]*256+w.data[3],c=w.data[4]*256+w.data[5];
    if(a==0xa1b0)acc=0;
    else if(a==0xa805)r[5]=acc>>15;
    else if(a==0x9fff)--r[7];
    else if((a&0xfe07)==0xa001)acc+=r[(a>>6)&7]*r[(a>>3)&7];
    else assert(a==0xf000 || a==0x83b6);
    if((c&0xfff0)==0x6000)r[c&15]=b;
    else if(b==0x2003)r[3]=int16_t(mem[r[8]]);
    else if(b==0x3005)mem[r[8]]=r[5];
    else if(b<0x100)r[b&7]=int16_t(mem[r[8+(b>>4)]++]);
    else if(b==0x1013 || b==0x1011){
      assert(r[9]>=delayBase && r[9]<delayBase+taps);
      mem[r[9]++]=r[b&7];
    }else assert(b==0x7000);
    pc+=c==0x97f8 && r[7]?-7:1;
  }
  return int16_t(mem[0x4ff]);
}
int main(){
  std::set<unsigned> ids;
  for(auto w:audioPatch102)assert(ids.insert(w.index).second && (w.index>=961 && w.index<=1003 || w.index>=109 && w.index<=111));
  assert(init());
  assert(mem[0x16e3]==100 && mem[0x16e4]==0xffa8 && mem[0x170a]==100);
  mem[0x16e3]=0;
  assert(!configure(3000) && !mem[enable]);
  assert(init());
  for(unsigned fs:{40625,42188}){
    mem[0xcdc]=fs==42188;
    for(int hz:{900,1000,1200,1500,1750,2000,2100,2350,2550,2700,3000,3500,4000,5000,6000}){
      assert(configure(hz));
      auto gain=[&](int f){
        std::complex<double> z=0;
        for(int i=0;i<36;i++)z+=double(int16_t(mem[coeff(i)]))*std::polar(1.,i*6.28318530718*f/fs);
        return 20*log10(abs(z)/32768);
      };
      assert(fabs(gain(0))<.01);
      printf("%u Hz edge %d: %.2f dB at edge, %.2f at +2 kHz, %.2f at 8 kHz\n",fs,hz,gain(hz),gain(hz+2000),gain(8000));
      assert(fabs(gain(hz)+3.01)<.15 && gain(hz+2000)<-20);
      for(int i=0;i<40;i++)assert(abs(run(i?0:32767)-(i<36?int16_t(mem[coeff(i)]):0))<=1);
    }
  }
  assert(configure(0) && !mem[enable]);
  for(int addr:{int(delayBase+8),int(coeff(22)),int(witness)}){
    fail=addr;assert(!configure(3000) && !mem[enable]);
  }
  fail=-1;running=false;assert(!configure(3000) && !mem[enable]);
  puts("FIR startup, impulse, bounds, response and failover OK");
}
