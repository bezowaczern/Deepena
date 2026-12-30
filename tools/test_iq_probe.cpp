// Simulate the FA81 response and exercise timing, validation and cleanup.
// This does not emulate DSP instruction execution.
#include "../src/iq_probe.h"
#include <cassert>
#include <cstdio>
using byte=uint8_t;
struct PatchWord{uint16_t index;byte data[6];};
byte tefAddress=0x64;
uint16_t handler;
unsigned version,reads,period=500;
uint32_t now;
uint32_t micros(){return now;}
void delayMicroseconds(unsigned us){now+=us;}
enum Fault {Good,BadMarker,BadReference,Torn,Constant,Drop,Slow,Stuck} fault;
static bool locked,failShort;
static unsigned shortReads;
struct TunerGuard {
  TunerGuard(){assert(!locked);locked=true;}
  ~TunerGuard(){assert(locked && WireClockRestored());locked=false;}
  static bool WireClockRestored();
};
byte highByte(uint16_t x){return x>>8;}
byte lowByte(uint16_t x){return x;}
struct BusMock {
  uint32_t clock=400000;
  uint16_t cell;
  uint32_t getClock(){return clock;}
  bool setClock(uint32_t c){clock=c;return true;}
  void beginTransmission(byte a){assert(a==tefAddress);}
  void write(byte *cmd,int size){
    assert(size==7 && cmd[0]==250 && cmd[1]==129 && cmd[4]==(version==102?16:0));
    cell=(cmd[5]<<8)|cmd[6];
  }
  int endTransmission(){return 0;}
} Wire;
bool TunerGuard::WireClockRestored(){return Wire.clock==400000;}
bool Tuner_Read_Memory_Now(uint16_t a,uint16_t &out){
  out=a==0x1923?handler:1;
  return true;
}
void Tuner_Write_Memory(uint16_t a,uint16_t v){
  assert(version==205 && a==0x1923);
  if(fault!=Stuck || v==0x63a7)handler=v;
}
bool Tuner_ReadBuffer(byte *b,unsigned n){
  assert(locked && (n==6 || n==8) && (version==102 || handler==0x63a7));
  if(n==6){++shortReads;if(failShort)return false;}
  now+=fault==Slow?3000:period;
  unsigned amp=1234,p=0;
  if(!reads)p=fault==BadReference?3:1;
  else if(reads<9)p=fault==Torn?55:amp;
  else{
    assert(Wire.cell==(version==102?0x04f6:0x050f));
    p=fault==Constant?0:(reads-9)*16384;
  }
  b[0]=p>>8;b[1]=p;b[2]=amp>>8;b[3]=amp;b[4]=0x49;b[5]=fault==BadMarker?0:0x51;
  return ++reads!=20 || fault!=Drop;
}
#include "../src/iq_probe_impl.h"
int main(){
  using namespace IqProbe;
  const Result results[]={OK,Marker,Reference,Duplicate,Static,Bus,Timeout,Restore};
  Capture block;
  for(version=102;version<=205;version+=103){
    for(int f=Good;f<=(version==205?Stuck:Slow);f++){
      reads=0;handler=123;now=0xffff8000;fault=Fault(f);
      assert(Tuner_ProbeIQ(version,block,true)==results[f]);
      assert(Wire.clock==400000 && (fault==Stuck || handler==123));
      if(!f){
        assert(block.rate()==2000 && block.maxGap==500);
        assert(block.data[0].i()==1234 && block.data[1].q()==1234);
        assert(block.data[2].i()==-1234 && block.data[3].q()==-1234);
      }
    }
  }
  assert(Tuner_ProbeIQ(0,block,false)==Unsupported);
  period=286;
  version=102;reads=0;fault=Good;
  assert(streamWindow(version,block.data,true,0)==OK && shortReads==128);
  failShort=true;
  assert(streamWindow(version,block.data,false,0)==Bus && Wire.clock==400000);
  reads=0;
  assert(streamWindow(version,block.data,true,0)==OK && shortReads==129);

  for(version=102;version<=205;version+=103){
    for(int f=Good;f<=(version==205?Stuck:Slow);f++){
      reads=0;handler=123;now=0xffff8000;fault=Fault(f);
      auto r=streamWindow(version,block.data,true,IqWater::extraUs);
      assert(r==(fault==Constant?OK:results[f]));
      assert(Wire.clock==400000 && (fault==Stuck || handler==123));
      if(!f){
        assert(reads==9+IqWater::n);
        assert(block.data[127].us-block.data[0].us==127*(period+IqWater::extraUs));
        assert(streamWindow(version,block.data,false,0)==OK);
        assert(reads==9+2*IqWater::n && handler==123 && Wire.clock==400000);
      }
    }
  }
  puts("IQ mock V102/V205: phase, rollover, faults and restoration OK");
}
