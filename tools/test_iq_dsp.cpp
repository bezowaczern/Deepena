// Host-side FA81 and capture protocol model. Does not emulate the DSP ISA.
#include "../src/waterfall.h"
#include "../src/if_filters.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
using byte=uint8_t;
struct PatchWord{uint16_t index;byte data[6];};
byte tefAddress=0x64;
uint16_t mem[8192],at;
uint32_t now=0xfffff000;
uint32_t micros(){return now;}
enum Fault {good,stall,shortRead,overrun,wrongOrder,constant,noRestore,fastFail,guardFault};
Fault fault;
unsigned transfers=0;
struct TunerGuard {};
byte highByte(uint16_t x){return x>>8;}
byte lowByte(uint16_t x){return x;}
struct Mock {
  unsigned clock=400000;
  unsigned getClock(){return clock;}
  bool setClock(unsigned c){
    if(c==1000000 && fault==fastFail)return false;
    clock=c;return !(c==400000 && fault==noRestore);
  }
  void beginTransmission(byte a){assert(a==tefAddress);}
  void write(byte *cmd,int size){
    assert(cmd[0]==250 && cmd[2]==1);
    at=(cmd[5]<<8)|cmd[6];
    if(cmd[1]==129){assert(size==7 && cmd[4]==16);return;}
    assert(size==9 && cmd[1]==2 && ((at>=0x1ecb && at<=0x1ed1) || at==0x1ffd));
    mem[at]=(cmd[7]<<8)|cmd[8];
    if(at!=0x1ecc || !mem[at] || fault==stall)return;
    const unsigned n=mem[at];
    assert(mem[0x1ecb]==0x1ecd && n<=152);
    for(unsigned j=0;j<n;j++){
      mem[mem[0x1ecb]++]=fault==constant?0:uint16_t(j*733);
      mem[mem[0x1ecb]++]=3000+j;
    }
    mem[at]=0;
    if(fault==guardFault && n==152)mem[0x1ffd]=0;
    if(fault==overrun)++mem[0x1ecb];
    now+=25*n;
  }
  int endTransmission(){return 0;}
} Wire;
bool Tuner_Read_Memory_Now(uint16_t a,uint16_t &v){now+=440;v=mem[a];return true;}
bool Tuner_ReadBuffer(byte *b,unsigned n){
  assert(n==8 && at>=0x1ecd && at+3<=0x1ffc);
  now+=310;
  if(fault==shortRead && at==0x1eed)return false;
  for(unsigned j=0;j<4;j++){
    uint16_t v=mem[at+(fault==wrongOrder?3-j:j)];
    b[2*j]=v>>8;b[2*j+1]=v;
  }
  ++transfers;return true;
}
#include "../src/iq_dsp102.h"
int main(){
  using namespace IqProbe;
  assert(IFSelect::panorama(7,2400,0)==7);
  assert(IFSelect::panorama(1,3000,6000)==3);
  assert(IFSelect::panorama(1,3000,10000)==12);
  assert(IFSelect::panorama(1,3000,17000)==14);
  assert(IFSelect::panorama(14,17000,6000)==14);
  Sample a[152];unsigned rate=0;
  assert(Dsp102::capture(a,true,rate)==Unsupported);
  Dsp102::active=true;
  for(unsigned osc:{0u,1u}){
    mem[0x0cdc]=osc;
    for(int i=0;i<100;i++){
      transfers=0;
      assert(Dsp102::capture(a,!i,rate)==OK && rate==(osc?42188:40625));
      assert(transfers==(i?76:78) && Wire.clock==400000);
      for(unsigned j=0;j<152;j++){
        assert(a[j].phase==uint16_t(j*733) && a[j].amplitude==3000+j);
        if(j)assert(a[j].us>a[j-1].us);
      }
    }
    for(int tone:{-7800,-2000,2000,7800}){
      for(int j=0;j<152;j++)a[j].phase=uint16_t(lround(65536.*tone*j/rate));
      for(bool invert:{false,true}){
        Water::Analyzer w;
        assert(w.burst(a,invert,rate,17000) && w.span==8500);
        auto row=w.history.line(0);
        int k=std::max_element(row,row+128)-row;
        assert(abs((k-64)*17000./128-(invert?-tone:tone))<70);
        assert(w.burst(a,invert,rate,0) && w.span*2==(osc?33700:32500));
        for(int i=0;i<128;i++)assert(!w.history.line(1)[i]);
      }
    }
    // Two equal carriers 600 Hz apart, centered on the window in phase.
    for(unsigned j=0;j<burstCount;j++){
      double z=20000*cos(2*3.141592653589793*300*(j-75.5)/rate);
      a[j].phase=z<0?32768:0;
      a[j].amplitude=uint16_t(lround(fabs(z)));
    }
    Water::Analyzer w;
    assert(w.burst(a,false,rate,17000));
    auto row=w.history.line(0);
    assert(row[62]>row[64] && row[66]>row[64]);
  }
  const Result expected[]={OK,Timeout,Bus,Reference,Reference,Static,Restore,Bus,Reference};
  for(int j=stall;j<=guardFault;j++){
    fault=Fault(j);
    assert(Dsp102::capture(a,fault!=stall,rate)==expected[j]);
    assert(rate==0 && !mem[0x1ecc] && Wire.clock==400000);
  }
  puts("V102 host model: 200 blocks, transfer bounds, 8 faults, 600 Hz pair, IF selection, clock restore and +/-7.8 kHz OK");
}
