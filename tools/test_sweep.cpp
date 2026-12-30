#include "../src/spectrum_data.h"
#include "../src/dial_resume.h"
#include "../src/station_list.h"
#include <cassert>
#include <cstdio>
using byte=uint8_t;
bool sweepActive,seek,tunerLost,muted,SQ,XDRMute,repaint,fullsearchrds;
uint32_t sweepHz,aftimer,tuningtimer,clockMs,actual;
static constexpr int LWLowEdgeSet=5,LWHighEdgeSet=513,MWLowEdgeSet=522,MWHighEdgeSet=1791,
  SWLowEdgeSet=1700,SWHighEdgeSet=32766,AIRLowEdgeSet=108000,AIRHighEdgeSet=327100;
DialResume::Position target;
byte band;
unsigned frequency_AM;
int reads;
uint32_t millis(){return clockMs;}
bool FineActive(){return target.mode==DEMOD_USB || target.mode==DEMOD_LSB;}
bool FMTuned(){return target.mode==DEMOD_WFM;}
void doBW(){}
void CWDecode(){assert(sweepActive);}
void RetuneAM(){actual=target.hz;}
void back(){}
int Home;
void open(int){}
bool tuneKHz(int k,int){actual=k*1000;return true;}
bool available(){return true;}
uint32_t dial(){return target.hz;}
DialResume::Position currentDial(){return target;}
struct {
  bool quiet=false;
  byte fine;
  void setMute(){quiet=true;}
  void setUnMute(){quiet=false;}
  void clearRDS(bool){}
  void setFMBandw(int){}
  void setAMBandw(int){}
  void SetFreq(int f,int extra){actual=f*10000+extra*1000;}
  void SetFreqFine(int f,int extra){actual=f*1000+extra*10;}
  void SetFreqAIR(int f,int extra=0){SetFreqFine(f,extra);}
  void SetFreqAM(int f,bool scan){assert(scan);actual=f*1000;}
  bool getStatus(int16_t &v,...){assert(quiet && FMTuned());v=++reads;return true;}
  bool getStatusAM(int16_t &v,...){assert(quiet && !FMTuned());v=++reads;return true;}
} radio;
#include "../src/waterfall.h"
Water::Analyzer *water;
void resetWater(){if(water)water->reset();}
#include "../src/spectrum_impl.h"
int main(){
  DialResume::Position cases[]={{BAND_FM,DEMOD_WFM,88003000,false,2},
    {BAND_LW,DEMOD_AM,225000,false,0},{BAND_MW,DEMOD_AM,1035000,false,0},
    {BAND_SW,DEMOD_LSB,7186370,false,2},{BAND_AIR,DEMOD_USB,144300010,false,3},
    {BAND_AIR,DEMOD_WFM,145500000,false,1},{BAND_AIR,DEMOD_AM,118016700,true,0}};
  for(auto p:cases) {
    target=p;band=p.band;frequency_AM=p.hz/1000;radio.fine=p.hz%1000/10;
    for(zoom=0;zoom<3;++zoom) {
      reads=0;
      beginSweep();
      for(int n=0;n<400 && sweeping();n++){clockMs+=12;sweepTick();}
      assert(!sweeping() && reads==151 && actual==p.hz && !radio.quiet);
      assert(levels[150]==151);
      beginSweep();sweepTick();scopeAction(1);
      assert(!sweeping() && actual==p.hz && !radio.quiet);
    }
  }
  target=cases[3];band=target.band;frequency_AM=target.hz/1000;radio.fine=37;
  zoom=0;reads=0;beginSweep();
  for(int i=0;i<2000 && sweeping();i++){++clockMs;sweepTick();}
  assert(passMs==1662 && reads==151);
  scopeAction(5);assert(cursor==150);
  int last=span.at(cursor);
  panScope(1);assert(span.at(cursor)==last+1);
  while(sweeping()){clockMs+=11;sweepTick();}
  assert(reads==201 && actual==target.hz);
  Water::Analyzer analyzer;
  water=&analyzer;
  beginSweep();
  for(int i=0;i<303;i++){clockMs+=11;sweepTick();}
  assert(!water->history.serial && !sweeping() && reads==352 && !radio.quiet);
  scopeAction(3);assert(sweeping() && span.step==2);
  int k=span.at(cursor);
  scopeAction(4);assert(!sweeping() && actual==k*1000u);
  puts("RF sweep and cancellation OK");
}
