#include "../src/station_list.h"
#include "../src/clock_rules.h"
#include <cassert>
#include <cstdio>

struct Preset {
  uint8_t band,demod,fine;
  unsigned frequency;
};
int main() {
  using namespace Stations;
  for (int f=64000;f<=108000;f++) {
    assert(nextFM(f,1)==(f==108000 ? 64000 : f+1));
    assert(nextFM(f,-1)==(f==64000 ? 108000 : f-1));
  }
  assert(broadcastBand(64000)==BAND_FM && broadcastBand(70000)==BAND_OIRT);
  assert(normalFM(74000,30,100)==74100 && normalFM(74100,-100,100)==74000);
  assert(normalFM(65000,-30,100)==64900 && normalFM(64900,100,100)==65000);
  assert(normalFM(87500,-100,100)==87400);
  Preset data[99]={};
  Index<99> index;
  index.build(data);
  assert(!index.size && index.freeSlot==0);
  data[0]={BAND_FM,255,1,9950};
  data[1]={BAND_SW,DEMOD_USB,12,14074};
  data[3]={BAND_OIRT,255,0,7000};
  data[4]={BAND_FM,255,0,6400};
  data[5]={BAND_AIR,DEMOD_AM,0,118008};
  index.build(data);
  assert(index.size==5 && index.freeSlot==2 && index.ids[0]==1 && index.ids[1]==4);
  assert(index.ids[2]==3 && index.ids[3]==0 && index.ids[4]==5);
  assert(hz(data[0])==99501000 && hz(data[1])==14074120 && hz(data[5])==118008300);
  for (int i=0;i<99;i++) data[i]={BAND_FM,255,0,unsigned(9500-i)};
  index.build(data);
  assert(index.size==99 && index.freeSlot==-1 && index.ids[0]==98 && index.ids[98]==0);
  data[32]={};
  index.build(data);
  assert(index.freeSlot==32 && index.size==98);
  using namespace ClockRules;
  assert(ctSeconds(60310,0,0)==1704067200);
  assert(!ctSeconds(60000,12,0) && !ctSeconds(60310,24,0) && !ctSeconds(60310,12,60));
  assert(manualUtc(240229,235959)+1==manualUtc(240301,0));
  assert(!manualUtc(250229,0) && !manualUtc(261231,235960));
  assert(validPair(1704067200,1704067260,60000));
  assert(!validPair(1704067200,1704067260,40000));
  assert(!validPair(1704067200,1704070860,60000));
  auto utc=manualUtc(261225,182000);
  assert(ctUtc(utc,3600,false)==utc);
  assert(ctUtc(manualUtc(261225,192000),3600,true)==utc);
  assert(utc+offset(utc,3600,Europe,7200)==manualUtc(261225,192000));
  assert(offset(manualUtc(260329,5959),3600,Europe,0)==3600);
  assert(offset(manualUtc(260329,10000),3600,Europe,0)==7200);
  assert(offset(manualUtc(261025,10000),3600,Europe,0)==3600);
  assert(offset(manualUtc(260308,65959),-18000,USA,0)==-18000);
  assert(offset(manualUtc(260308,70000),-18000,USA,0)==-14400);
  assert(offset(manualUtc(261101,60000),-18000,USA,0)==-18000);
  assert(offset(utc,3600,Broadcast,7200)==7200);
  assert(offset(utc,3600,Broadcast,INT32_MIN)==3600);
  assert(offset(utc,-12600,Fixed,3600)==-12600);
  puts("Station and clock tests passed");
}
