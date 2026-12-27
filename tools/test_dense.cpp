#include "../src/ft_receiver.h"
#include "../src/ftx/encode.h"
#include "../src/ft_panel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <random>
static int hits,phaseUs,firstUs,lastUs;
static bool seen[20];
static void check(const ft::Report &r) {
  assert(phaseUs>=12000000 && phaseUs<15000000);
  if(!hits) firstUs=phaseUs;
  lastUs=phaseUs;
  int n=-1;
  assert(sscanf(r.message,"CQ K1A%*c FN%d",&n)==1 && n>=0 && n<20);
  assert(abs(r.hz-(200+n*134))<=4);
  assert(!seen[n]); seen[n]=true;
  ++hits;
}
int main() {
  FT::History log;
  log.tune(3573000);
  for(int i=0;i<150;i++) assert(log.push()==i%128);
  assert(log.count==128 && log.back(0)==21 && log.back(127)==22);
  assert(!log.tune(3574000) && log.tune(7074000) && log.count==0);
  FT::MultiTap edit;
  edit.begin("",true);
  int ms=0;
  for(int d:{5,5,6,6,6,0,2}) edit.press(d,ms+=150);
  assert(!strcmp(edit.text,"KO02"));
  edit.press(2,ms+=900); edit.press(2,ms+=900);
  assert(!strcmp(edit.text,"KO02AA"));
  edit.begin("",false);
  for(int d:{7,7,7,7}) edit.press(d,ms+=150);
  ms+=900;
  for(int d:{7,7,5,5,5,5,6,6}) edit.press(d,ms+=150);
  ms+=900;
  for(int d:{6,6,6}) edit.press(d,ms+=150);
  assert(!strcmp(edit.text,"SQ5NO"));
  edit.press(127,ms);
  assert(!strcmp(edit.text,"SQ5N"));
  ft::Receiver rx(ft::FT8);
  assert(rx.ready());
  uint8_t tones[20][79];
  for(int i=0;i<20;i++) {
    ftx_message_t msg;
    char text[32];
    snprintf(text,sizeof text,"CQ K1A%c FN%02d",'A'+i,i);
    assert(ftx_message_encode(&msg,nullptr,text)==FTX_MESSAGE_RC_OK);
    ft8_encode(msg.payload,tones[i]);
  }
  for(int base=0;base<60000000;base+=15000000) {
    hits=firstUs=lastUs=0;
    memset(seen,0,sizeof(seen));
    std::mt19937 rand(7);
    double phase[20]={};
    int last=0;
    for(int t=0;t<15000000;t+=500+rand()%251) {
      double value=int(rand()%1001)-500;
      for(int i=0;i<20;i++){
        int us=t-500000-(i%5-2)*40000;
        if(us<0 || us>=79*160000) continue;
        phase[i]+=6.283185307*(t-last)*(200+i*134+6.25*tones[i][us/160000])/1e6;
        value+=1200*sin(phase[i]);
      }
      phaseUs=t;
      rx.sample(base+t,value,check);
      last=t;
    }
    phaseUs=0;
    rx.sample(base+15000000,0,check);
    assert(firstUs>=12000000 && firstUs<12500000);
    printf("Slot %d, first %.3f, last %.3f s: ",base/1000000,firstUs/1e6,lastUs/1e6);
    printf("%d /20, rate %d\n",hits,rx.rate());
    assert(rx.rate()>=1500 && rx.rate()<=1700);
#ifdef FT_TEST_COMPACT
    assert(hits>=16);
#else
    assert(hits==20);
#endif
  }

  // A deliberately late frame needs the third sync array near the deadline.
  hits=0;
  memset(seen,0,sizeof(seen));
  double angle=0;
  for(phaseUs=0;phaseUs<15000000;phaseUs+=500) {
    int pos=phaseUs-2080000;
    int16_t v=0;
    if(pos>=0 && pos<79*160000) {
      angle+=2*3.141592653589793*(200+6.25*tones[0][pos/160000])/2000;
      v=4000*sin(angle);
    }
    rx.sample(60000000+phaseUs,v,check);
  }
  assert(hits==1 && firstUs>=14500000);
  printf("Late frame at %.3f s\n",firstUs/1e6);
}
