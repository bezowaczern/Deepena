#include "../src/dial_resume.h"
#include <cassert>
#include <map>
#include <string>
#include <algorithm>
using std::min;
using byte=uint8_t;
using namespace DialResume;
static std::map<std::string,uint64_t> flash;
static int writes;
static bool fail;
struct Preferences {
  bool begin(const char *,bool){return true;}
  bool isKey(const char *k){return flash.count(k);}
  uint64_t getULong64(const char *k,uint64_t){return flash.at(k);}
  int putULong64(const char *k,uint64_t value){
    ++writes;if(fail)return 0;
    flash[k]=value;return 8;
  }
  void end(){}
};
namespace Deepena {void event(const char*){}}
uint32_t clockMs=0;
uint32_t millis(){return clockMs;}
static byte band=BAND_FM,stepsize,lmModes[2];
static bool sweepActive,seek,scandxmode,XDRScan,tunerLost,finestep;
static unsigned frequency=8800,frequency_OIRT,frequency_LW,frequency_MW,frequency_SW,frequency_AIR,frequency_AM;
struct Radio {
  byte nr=0,demod=0,demodAIR=0,fine=0;
  bool hasSAM(){return true;}
  bool hasToneFilter(){return true;}
  void SetFreq(int k,int digit){assert(unsigned(k)==(band==BAND_FM?frequency:frequency_OIRT));fine=digit;}
  void SetFreqFine(unsigned k,int digit){assert(k==frequency_AM); fine=digit;}
  void SetFreqAIR(unsigned k,int digit){SetFreqFine(k,digit);}
} radio;
byte Demod(){
  if(band==BAND_AIR)return radio.demodAIR;
  if(band==BAND_LW || band==BAND_MW)return lmModes[band-BAND_LW];
  return radio.demod;
}
bool FineActive(){return Demod()!=DEMOD_AM && Demod()!=DEMOD_SAM && Demod()!=DEMOD_WFM;}
bool AirHundredHz(){return finestep;}
bool BandSelectable(byte b){return b<=BAND_AIR && b!=BAND_GAP;}
bool inRange(byte b,unsigned k){
  unsigned low[]={65000,64000,0,5,520,1700,108000},high[]={74000,108000,0,513,1791,32766,327100};
  return k>=low[b] && k<=high[b];
}
uint32_t dial(){
  if(band<BAND_GAP)return (band==BAND_FM?frequency:frequency_OIRT)*10000+radio.fine*1000;
  return carrierHz(frequency_AM,radio.fine,band==BAND_AIR && Demod()==DEMOD_AM && !finestep);
}
namespace Console {
#include "../src/dial_resume_impl.h"
}
static void poll(uint32_t dt){clockMs+=dt;Console::saveDialIfStable();}
static void boot(){
  Console::resume=Saver{};
  radio=Radio{};
  band=BAND_FM;frequency=8800;stepsize=1;finestep=false;
  frequency_LW=frequency_MW=frequency_SW=frequency_AIR=frequency_OIRT=0;
  lmModes[0]=lmModes[1]=0;
  Console::loadDial();
  frequency_AM=band==BAND_LW?frequency_LW:band==BAND_MW?frequency_MW:band==BAND_SW?frequency_SW:frequency_AIR;
  Console::restoreDial();
}
int main(){
  boot();poll(5000);assert(writes==0);
  for(unsigned i=0;i<1000;i++){frequency=9000+i;poll(20);}
  assert(!writes);
  poll(2999);assert(!writes);
  poll(1);assert(writes==1);
  poll(10000);assert(writes==1);
  frequency=9111;poll(1);poll(2500);boot();
  assert(frequency==9999 && writes==1);
  scandxmode=true;
  for(int i=0;i<30;i++){frequency=9300+i;poll(4000);}
  assert(writes==1);scandxmode=false;
  for(Position p: {Position{BAND_FM,DEMOD_WFM,88003000,false,2},
       {BAND_OIRT,DEMOD_WFM,67123000,false,0},{BAND_LW,DEMOD_USB,225070,false,1},
       {BAND_MW,DEMOD_CW,1215100,false,3},{BAND_SW,DEMOD_LSB,7186370,false,2},
       {BAND_SW,DEMOD_USB,7186370,false,2},{BAND_SW,DEMOD_FT4,7047500,false,3},
       {BAND_AIR,DEMOD_USB,144300010,false,3},{BAND_AIR,DEMOD_NFM,145512500,false,2},
       {BAND_AIR,DEMOD_AM,118017000,false,1},{BAND_AIR,DEMOD_AM,118016700,true,0}}){
    assert(p.valid(true,true));
    auto record=p.pack(1234);
    assert(Position::unpack(p.band,record)==p);
    // Use one new sequence number on each subsequent simulated restart.
    flash[Console::dialKeys[p.band]]=p.pack(Console::resume.sequence+1);
    boot();
    assert(Console::currentDial()==p);
    int prior=writes;
    poll(6000);poll(6000);assert(prior==writes);
  }
  assert(dial()==118016700);
  radio.nr=3;poll(1);poll(3000);assert(writes==2);
  boot();assert(radio.nr==3);
  fail=true;radio.nr=1;poll(1);poll(3000);assert(writes==3);
  poll(59999);assert(writes==3);
  fail=false;poll(1);assert(writes==4);
  flash["dial2s"]=Position{BAND_SW,DEMOD_USB,88000000,false,1}.pack(900);
  boot();assert(band==BAND_AIR && radio.nr==1);
  Saver timer;
  auto p=Console::currentDial();
  assert(!timer.due(p,UINT32_MAX-1500,false));
  assert(timer.due(p,1500,false));
  timer.accept(p,serialMask);
  assert(timer.newer(p.pack(0)));
  for(unsigned level=0;level<=3;level++){
    flash.clear();
    // Original 0.9.1 encoding, including sequence bits next to the NR field.
    flash["dial1s"]=(uint64_t(23)<<34)|(uint64_t(level)<<32)|0x80000000u|
                     (uint32_t(DEMOD_LSB)<<26)|718637;
    int before=writes;
    boot();poll(5000);
    assert(writes==before && radio.nr==level*3 && dial()==7186370 && Demod()==DEMOD_LSB);
    radio.nr=8;poll(1);poll(3000);boot();
    assert(radio.nr==8 && writes==before+1 && Console::resume.sequence==24);
    for(byte n=0;n<=9;n++){
      radio.nr=n;poll(1);poll(3000);boot();
      assert(radio.nr==n && dial()==7186370);
    }
    radio.nr=10;poll(1);poll(3000);boot();assert(radio.nr==9);
  }
  puts("Dial resume and write count OK");
}
