#include <initializer_list>
#include "../src/waterfall.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstdlib>
using namespace IqWater;
static IqProbe::Sample frame[n];
static Water::Analyzer a;
static void tone(float f,unsigned spacing){
  static uint32_t base=0xffff8000u; base+=60000;
  for(unsigned k=0;k<n;k++){
    unsigned t=k*spacing+((k*17)%7);
    frame[k]={uint32_t(base+t),uint16_t(lroundf(f*t*.065536f)),5000};
  }
}
static void replay(const char *file){
  FILE *fp=fopen(file,"r");assert(fp);
  char line[256];assert(fgets(line,sizeof(line),fp));
  a.reset();
  for(int j=0;j<2;j++){
    unsigned dial=0;
    for(auto &v:frame){
      unsigned phase,amp;
      assert(fgets(line,sizeof(line),fp));
      assert(sscanf(line,"%u,%u,%u,%u",&dial,&v.us,&amp,&phase)==4);
      v.phase=phase;v.amplitude=amp;
    }
    bool ok=a.wide(frame,true,false);
    printf("%s %d: %s %u S/s %d Hz\n",file,j,ok?"accepted":"discarded",a.iq.rate,a.iq.peakHz);
    assert(ok==(frame[1].us-frame[0].us<400));
    if(ok){
      int expected=dial==6019000?-474:dial==6018000?540:dial==6020000?-1447:961;
      assert(abs(a.iq.peakHz-expected)<65);
      assert(!a.history.serial); // no unvalidated row, even with a strong peak
    }
  }
  fclose(fp);
}
int main(int argc,char **argv){
  for(float f:{-1470.f,-1000.f,-220.f,474.f,1130.f,1470.f}){
    a.reset();
    for(unsigned spacing:{286u,304u}){
      tone(f,spacing);
      assert(a.wide(frame,false,spacing==304,3000));
      assert(fabs(a.iq.peakHz-f)<13 && !a.iq.alias);
    }
    assert(a.iq.comparisons==1 && a.history.serial==1);
    assert(a.history.line(0)[lround((f+1500)*n/3000)]>235);
  }
  for(float f:{-2600.f,2100.f,2451.f,2700.f,3100.f}){
    a.reset();tone(f,286);assert(a.wide(frame,false,false,3000));
    int first=a.iq.peakHz;
    tone(f,304);assert(a.wide(frame,false,true,3000));
    printf("input %.0f Hz -> %d / %d Hz, alias=%d\n",f,first,a.iq.peakHz,a.iq.alias);
    assert(a.iq.alias && a.history.serial==1);
    for(unsigned k=0;k<n;k++)assert(a.history.line(0)[k]<100);
  }
  // Folded strong tone alongside a genuine carrier 14 dB lower.
  a.reset();
  for(unsigned spacing:{286u,304u}){
    tone(2100,spacing);
    for(auto &v:frame){
      double t=uint32_t(v.us-frame[0].us)*1e-6;
      float i=v.i()+1000*cos(2*M_PI*450*t),q=v.q()+1000*sin(2*M_PI*450*t);
      v.amplitude=lround(hypot(i,q));
      v.phase=uint16_t(lround(atan2(q,i)*65536/(2*M_PI)));
    }
    assert(a.wide(frame,false,spacing==304,3000));
    if(spacing==286)continue;
    auto row=a.history.line(0);
    assert(row[4]<80);
    assert(row[83]>150 && row[83]>row[78] && row[83]>row[88]);
  }
  assert(a.iq.alias && abs(a.iq.aliasHz+1400)<20);
  // AUTO uses both measured cadences, including frequencies above 1.5 kHz.
  for(float f:{-1560.f,1560.f}){
    a.reset();
    for(unsigned j=0;j<20;j++){
      tone(f,286+(j%2)*extraUs);
      assert(a.wide(frame,false,j%2));
      if(a.iq.ready){
        unsigned width=2*a.span;
        assert(width>3100 && width+80<=a.iq.rate && width+80<=a.iq.otherRate);
        assert(a.history.line(0)[lround((f/width+.5)*n)]>230);
      }
    }
    assert(a.history.serial==18);
    printf("AUTO %u Hz, %.0f Hz tone preserved\n",2*a.span,f);
  }
  for(unsigned width:widths){
    if(width>3000)continue;
    a.reset();
    tone(100,306);assert(a.wide(frame,false,false,width));
    tone(100,324);assert(a.wide(frame,false,true,width));
    if(!width){tone(100,306);assert(a.wide(frame,false,false));}
    assert(a.history.serial==1 && 2*a.span==(width?width:3000));
    assert(abs(a.iq.peakHz-100)<13);
  }
  a.reset();tone(800,286);frame[42].us+=500;
  assert(!a.wide(frame,false,false) && !a.history.serial && a.iq.gaps==1);
  tone(800,308);assert(a.wide(frame,true,false));
  tone(800,326);assert(a.wide(frame,true,true));
  tone(800,308);assert(a.wide(frame,true,false));
  assert(a.span==1490 && abs(a.iq.peakHz+800)<13);
  for(unsigned j=0;j<26;j++){
    tone(800,j%2?286:304);assert(a.wide(frame,true,j%2==0));
  }
  assert(a.span==1600);
  // Same detector frequency as the 6021 kHz recording, near live rates.
  a.reset();
  for(unsigned j=0;j<20;j++){
    tone(2451,307+(j%2)*extraUs);
    assert(a.wide(frame,false,j%2));
    if(a.iq.ready){
      assert(a.iq.alias);
      for(unsigned k=0;k<n;k++)assert(a.history.line(0)[k]<100);
    }
  }
  assert(a.history.serial>=17);
  // Long repeated acquisition with occasional dropouts and timestamp wrap.
  a.reset();
  for(unsigned j=0;j<10000;j++){
    tone(474,j%2?324:306);
    for(auto &v:frame)v.us+=0xf0000000u;
    if(j%100==0)frame[5].us+=900;
    assert(a.wide(frame,true,j%2)==(j%100!=0));
  }
  assert(a.history.serial==9800 && a.iq.rejected==100 && !a.iq.suspect);
  printf("10000 windows: %u rows, %u discarded, %u false warnings\n",
         a.history.serial,a.iq.rejected,a.iq.suspect);
  for(int i=1;i<argc;i++)replay(argv[i]);
}
