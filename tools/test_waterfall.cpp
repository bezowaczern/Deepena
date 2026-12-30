#include "../src/waterfall.h"
#include "../src/tuning_steps.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
int main(){
  Water::Analyzer a;
  for(int rate:{761,873,1600})for(bool flip:{false,true}){
    a.reset();
    for(int n=0;n<128*32;n++){
      uint32_t t=uint32_t(1000000ULL*n/rate)+(n%3)*15;
      float phi=t*2*3.14159265f*100/1000000;
      bool done=a.push({uint32_t(0xffff0000u+t),int16_t(5000*cosf(phi)),int16_t(5000*sinf(phi))},flip);
      assert(done==(n%128==127));
    }
    assert(a.history.serial==32 && abs(int(a.rate)-rate)<=2);
    auto row=a.history.line(29);
    int peak=std::max_element(row,row+128)-row;
    assert(abs(peak-(flip?32:96))<=2);
    a.push({1,1,1},false);
    a.iq.previousRate=3400;
    auto value=row[peak];
    a.retune();
    assert(value && a.history.serial==32 && a.history.line(29)[peak]==value);
    assert(!a.used && !a.iq.previousRate);
    for(int i=0;i<Water::H;i++)a.history.next()[0]=i;
    for(int i=0;i<Water::H;i++)assert(a.history.line(i)[0]==Water::H-1-i);
  }
  a.reset();
  a.push({1,1,1},false);
  a.push({8000,1,1},false);
  assert(a.used==1 && a.history.serial==0);
  for(int b:{BAND_OIRT,BAND_FM,BAND_LW,BAND_MW,BAND_SW,BAND_AIR}){
    for(int m=0;m<=DEMOD_FT2;m++){
      auto opts=Steps::forMode(b,m);
      assert(opts.count<=16 && opts.hz[0]==0);
      for(int i=1;i<opts.count;i++)assert(opts.hz[i]>opts.hz[i-1] && opts.index(opts.hz[i])==i);
    }
  }
  assert(Steps::move(7100990,1,10,1700000,32766000)==7101000);
  assert(Steps::move(144000000,2,12500,108000000,210000000)==144025000);
  assert(Steps::move(64000000,-1,1000,64000000,108000000)==108000000);
  puts("Waterfall IQ, mirror, jitter, rollover, gaps and tuning steps OK");
}
