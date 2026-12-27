#include "../src/battery.h"
#include <cassert>
#include <cstdio>
static void feed(Battery::Gauge &g,int mv,uint32_t t){
  int values[]={mv+1,0,5000,mv-2,mv,mv+300,mv,mv-3,mv};
  assert(g.sample(values,9,t));
}
int main(){
  using namespace Battery;
  assert(percent(2900)==0 && percent(4300)==100 && percent(3800)==50);
  for(int v=2600;v<=4500;v++) assert(percent(v)<=percent(v+1));
  Gauge g;
  assert(!g.sample(nullptr,0,123) && !g.mv);
  feed(g,3800,1000);
  assert(g.level==50 && g.mv==3800);
  assert(!g.sample(nullptr,0,6000) && g.stale(6000) && g.level==50 && g.stamp==1000);
  Timer startup;
  startup.restart(2000);
  assert(!startup.due(4999,true)&&startup.due(5000,true));
  startup.restart(5000);
  assert(startup.due(8000,true));
  startup.restart(8000);
  assert(!startup.due(11000,true)&&startup.due(68000,true));
  int cold[]={0,0,3798,3800,3802,3800,0,0,3800};
  Gauge boot;
  assert(boot.sample(cold,9,8000)&&boot.level==50);
  Gauge recovery;
  feed(recovery,3050,100);
  assert(recovery.level<10);
  feed(recovery,3400,350);
  feed(recovery,3650,600);
  feed(recovery,3656,850);
  assert(recovery.mv==3656 && recovery.level==percent(3656) && !recovery.rising);
  feed(recovery,3820,60850);
  assert(recovery.mv==3820 && recovery.level==percent(3820) && !recovery.rising);
  feed(recovery,3890,120850);
  assert(recovery.level==percent(3890) && !recovery.rising);
  int stable=recovery.level;
  feed(recovery,4200,240850);
  assert(recovery.level==stable+1 && recovery.rising && !recovery.settling);
  Gauge depleted;
  feed(depleted,3200,0xfffffff0);
  feed(depleted,3202,240);
  feed(depleted,3190,60240);
  assert(depleted.level<10 && !depleted.rising);
  Timer timer;
  timer.restart(1000);
  assert(!timer.due(60999) && timer.due(61000));
  feed(g,3814,61000);
  assert(g.rising && g.level>50 && !g.stale(121000));
  feed(g,4200,121000);
  assert(g.level==100 && !g.rising);
  feed(g,3800,181000);
  int before=g.level;
  feed(g,4200,241000);
  assert(g.level==before+1 && !g.stale(301000));
  assert(g.stale(312000));
  feed(g,3450,380000);
  assert(g.level<10 && !g.rising);
  feed(g,3800,0xfffffff0);
  timer.restart(0xfffffff0);
  assert(!timer.due(200) && timer.due(60000) && !g.stale(200));
  assert(!g.sample(nullptr,0,60000) && g.stale(60000) && !g.rising);
  puts("Battery tests OK");
}
