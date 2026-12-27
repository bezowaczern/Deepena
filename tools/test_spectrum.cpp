#include "../src/spectrum_data.h"
#include "../src/dial.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
int main() {
  Spectrum::Range r;
  for(int step: {1,5,10,50,100}) for(int centre:{5,225,513}) {
    r.set(centre,5,513,step);
    assert(r.first>=5 && r.at(150)<=513 && r.step>0);
    assert(abs(r.at(r.index(centre))-centre)<=r.step);
  }
  r.set(88000,64000,108000,100);
  assert(r.at(75)==88000 && r.at(150)==95500);
  for(int hz=144000000;hz<146000000;hz+=10){
    int centre=vhfUsbCentre(hz);
    assert(centre%100==0 && abs(centre-hz-1500)<=50);
    int shift=(centre-hz)*65536/40612;
    assert(abs(centre-int(shift*40612L/65536)-hz)<=1);
  }
  Spectrum::Mpx fft;
  for(int rate:{162500,168750}) for(int tone:{19000,38000,57000}) {
    for(int i=0;i<512;i++) fft.samples[i]=int8_t(100*sin(6.283185307*tone*i/rate)+9);
    fft.compute(rate);
    int peak=std::max_element(fft.level,fft.level+151)-fft.level;
    assert(peak==tone/500 && fft.level[peak]>60);
  }
  for(auto &x:fft.samples)x=10;
  fft.compute(162500);
  for(auto x:fft.level)assert(!x);
  puts("MPX, sweep and USB offsets OK");
}
