#pragma once
#include <stdint.h>
#include <string.h>

namespace FT {
inline int bandKey(uint32_t hz) {
  static const uint32_t edges[][2]={
    {1800,2000},{3500,4000},{5250,5450},{7000,7300},{10100,10150},
    {14000,14350},{18068,18168},{21000,21450},{24890,24990},{26960,27410},
    {28000,29700},{50000,54000},{70000,70500},{144000,148000}};
  for (auto &edge:edges) if (hz>=edge[0]*1000 && hz<=edge[1]*1000) return edge[0];
  return 0;
}
// USB dial in Hz, indexed in FT8, FT4, FT2 order. See docs for fallback channels.
inline uint32_t presetHz(uint32_t hz, unsigned mode) {
  static const struct { int band; uint32_t dial[3]; } presets[] = {
    {1800, {1840000, 1843000, 1839000}},
    {3500, {3573000, 3575000, 3577000}},
    {5250, {5357000, 5360000, 5357000}},
    {7000, {7074000, 7047500, 7052000}},
    {10100, {10136000, 10140000, 10144000}},
    {14000, {14074000, 14080000, 14084000}},
    {18068, {18100000, 18104000, 18108000}},
    {21000, {21074000, 21140000, 21144000}},
    {24890, {24915000, 24919000, 24923000}},
    {28000, {28074000, 28180000, 28184000}},
    {144000, {144174000, 144150000, 144170000}},
  };
  int key=bandKey(hz);
  if(mode<3) for(auto &p:presets) if(p.band==key) return p.dial[mode];
  return 0;
}
struct MultiTap {
  char text[14]={};
  uint32_t last=0;
  int key=-1,index=0;
  bool locator=false;
  static const char *letters(int k) {
    static const char *groups[]={"0","1/","ABC2","DEF3","GHI4","JKL5","MNO6","PQRS7","TUV8","WXYZ9"};
    return groups[k];
  }
  void begin(const char *s,bool grid) {
    locator=grid; key=-1;
    strncpy(text,s,sizeof(text)-1); text[13]=0;
  }
  bool cycling(uint32_t now) const { return key>=0 && now-last<850; }
  void press(int digit,uint32_t now) {
    int len=strlen(text);
    if (digit==127) { if(len) text[len-1]=0; key=-1; return; }
    if (digit<0 || digit>9) return;
    bool same=cycling(now) && digit==key;
    int pos=len-int(same);
    if (pos>=(locator?6:13)) return;
    if(locator && (pos==2 || pos==3)) {
      text[pos]='0'+digit; key=-1;
    } else {
      const char *g=letters(digit);
      int n=strlen(g);
      if(locator) {
        while(n && (g[n-1]<'A' || g[n-1]>(pos<2?'R':'X'))) --n;
        if(!n) return;
      }
      index=same?(index+1)%n:0;
      text[pos]=g[index]; key=digit; last=now;
    }
    text[pos+1]=0;
  }
};
constexpr int capacity=128;
struct History {
  uint8_t head=0,count=0;
  int band=-1;
  bool tune(uint32_t hz) {
    int next=bandKey(hz);
    if(next==band) return false;
    band=next; head=count=0;
    return true;
  }
  int push() {
    int i=head;
    head=(head+1)%capacity;
    if(count<capacity) ++count;
    return i;
  }
  int back(int i) const { return (head+capacity-1-i)%capacity; }
};
}
