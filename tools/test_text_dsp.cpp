#include <cassert>
#include <random>
#include <cstdio>
#include <cmath>
#include <string>
#include <cstring>
#include "../src/tone_sample.h"
using byte=uint8_t;
using std::min;
using std::max;
#define constrain(x,a,b) min(max((x),(a)),(b))
#define PROGMEM
#define pgm_read_byte(p) (*(p))
#define pgm_read_word(p) (*(p))
#define PI 3.141592653589793
static std::string text;
static void add(char c){text+=c;}
static unsigned millis(){return 0;}
static byte rttyMode;
static struct { int rttyShift; } radio;
#include "../src/text_dsp.h"

static std::mt19937 rng(314159);
static std::normal_distribution<double> noise(0,68);
static ToneSample iq(unsigned t,double phase,double level) {
  return {uint32_t(0xfff80000+t),int16_t(level*cos(phase)+noise(rng)),int16_t(level*sin(phase)+noise(rng))};
}
static void testRtty(bool reverse,bool mirror) {
  radio.rttyShift=rttyMode==1?450:170;
  rttyReset();text.clear();
  std::string bits(8,'1');
  for(int code:{31,10,3,16,16,21,4,27,23,19,1,31}) {
    bits+='0';
    for(int i=0;i<5;i++) bits+='0'+((code>>i)&1);
    bits+="11";
  }
  double phase=0;
  ToneSample prev=iq(0,phase,950);
  for(unsigned t=0;t/RTTY_BIT_US<bits.size();) {
    bool mark=bits[t/RTTY_BIT_US]=='1';
    unsigned dt=1100+rng()%680;
    phase+=2*PI*dt*1e-6*(12+(mark!=reverse?.5:-.5)*radio.rttyShift)*(mirror?-1:1);
    t+=dt;
    auto s=iq(t,phase,900+200*sin(t*.00001));
    rttySample(s,prev,mirror,reverse);
    prev=s;
  }
  printf("RTTY %d reverse %d mirror %d [%s]\n",rttyMode,reverse,mirror,text.c_str());
  assert(text=="RATTY 123");
  rtty.receiving=true;
  ToneSample late=prev;late.t+=20000;
  rttySample(late,prev,mirror,reverse);
  assert(!rtty.receiving);
}
static void testPsk(int offset) {
  pskReset();text.clear();
  std::string bits(50,'0');
  // Independently specified PSK31 Varicode for "test ".
  for(int n=0;n<3;n++) bits+="101001100101110010100100";
  bits+=std::string(10,'0');
  double sign=1;
  ToneSample prev=iq(0,0,800);
  for(unsigned t=0,index=0;t/32000<bits.size();t+=950+rng()%550) {
    while(index<t/32000) if(bits[index++]=='0') sign=-sign;
    double gain=bits[index]=='0'?cos(PI*(t%32000)/32000.):1;
    auto s=iq(t,2*PI*offset*t*1e-6,sign*gain*(850+220*sin(t*.000008)));
    pskSample(s,prev);
    prev=s;
  }
  printf("BPSK31 %+d Hz [%s]\n",offset,text.c_str());
  assert(text=="test test test ");
  psk.bits=15;
  ToneSample late=prev;late.t+=23000;
  pskSample(late,prev);
  assert(!psk.bits && !psk.last && !psk.summing);
}
int main(){
  setbuf(stdout,nullptr);
  ToneQueue queue;
  ToneSample ring[4],s;
  queue.head=queue.tail=UINT32_MAX-1;
  for(unsigned i=0;i<5;i++) queue.push<4>(ring,{i,1,2});
  assert(queue.lost==1);
  for(unsigned i=0;i<4;i++) assert(queue.pop<4>(ring,s)&&s.t==i);
  assert(!queue.pop<4>(ring,s));
  for(rttyMode=0;rttyMode<3;rttyMode++) for(bool rev:{false,true}) for(bool mirror:{false,true}) testRtty(rev,mirror);
  for(int offset:{0,-9,12}) testPsk(offset);
  rttyMode=0;rttyReset();pskReset();text.clear();
  ToneSample prev={};
  for(unsigned t=1000;t<10000000;t+=1000) {
    auto x=iq(t,0,0);
    rttySample(x,prev,false,false);
    pskSample(x,prev);
    prev=x;
  }
  assert(text.empty());
}
