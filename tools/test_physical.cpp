#include <initializer_list>
#include "../src/physical.h"
#include "../src/if_filters.h"
#include <cassert>
#include <cstdio>
int main() {
  Physical::Config c;
  assert(c.valid());
  c.source=Physical::Encoder;
  assert(!c.valid());
  c.touch=0;assert(c.valid());
  Physical::Quadrature q;
  int sum=0;
  for(int s: {1,0,1,3,2,0})sum+=q.step(s);
  assert(sum==1);
  for(int s: {2,3,1,0})sum+=q.step(s);
  assert(sum==0);
  Physical::Gate gate;
  assert(gate.pass(c.threshold(0),-500,false,false,0,300));
  assert(!gate.pass(c.threshold(30),190,false,false,1,300));
  assert(gate.pass(c.threshold(30),200,false,false,2,300));
  assert(gate.pass(c.threshold(30),170,false,false,4,300));
  assert(gate.pass(c.threshold(30),100,false,false,303,300));
  assert(!gate.pass(c.threshold(30),100,false,false,304,300));
  assert(gate.pass(c.threshold(100),0,true,true,305,300));
  assert(!gate.pass(c.threshold(100),0,false,true,306,300));
  unsigned ids[]={1,2,3,4,12,15,16};
  for(unsigned i=1;i<=7;++i)assert(IFSelect::filter(true,i)==ids[i-1]);
  for(unsigned i=1;i<=14;++i)assert(IFSelect::filter(false,i)==i);
  assert(IFSelect::samOffset(18)==200 && IFSelect::samOffset(170)==7800);
  puts("Encoder, squelch and IF mapping OK");
}
