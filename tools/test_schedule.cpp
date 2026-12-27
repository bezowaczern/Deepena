#include "../src/schedule_rules.h"
#include "../src/ft_pacing.h"
#include <cassert>
#include <cstdio>
int main() {
  using namespace ScheduleRules;
  const int sun=ClockRules::manualUtc(261227,0)/86400;
  assert(inSeason("B26",sun) && !inSeason("A26",sun));
  assert(inSeason("B26",ClockRules::manualUtc(261025,0)/86400));
  assert(!inSeason("B26",ClockRules::manualUtc(270328,0)/86400));
  assert(calendar("25Dec")==12 && calendar("1.Su")==13);
  assert(matches(0,1440,25,12,120,sun-2,-1,"B26"));
  assert(!matches(0,1440,25,12,120,sun,-1,"B26"));
  assert(matches(0,1440,64,13,0,sun-21,6,"B26"));
  assert(!matches(0,1440,64,13,0,sun,6,"B26"));
  assert(matches(1380,60,64,0,59,sun+1,0,"B26"));
  assert(!matches(1380,60,64,0,60,sun+1,0,"B26"));
  assert(matches(1380,60,64,0,-1,sun+1,-1,"B26"));
  assert(!matches(1380,60,64,0,59,sun+1,6,"B26"));
  assert(matches(1380,60,64,0,59,0,0,"B26"));
  assert(!matches(1380,60,64,0,59,0,6,"B26"));
  ft::Pacing clock;
  unsigned amount=0;
  for(unsigned i=1;i<=64000;i++) {
    assert(clock.yieldTick(true)==(i%64==0));
    unsigned jitter=clock.jitter();
    assert(jitter<64);amount+=jitter;
  }
  assert(amount/64000>=30 && amount/64000<=32);
  for(unsigned i=0;i<20;i++) assert(clock.yieldTick(false) && clock.ticks()<=32);
  assert(clock.ticks()==32);
  clock.yieldTick(true);
  assert(clock.ticks()==1 && ft::maxReads==4040);
  puts("UTC schedules and sampler pacing OK");
}
