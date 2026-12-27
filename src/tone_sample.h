#pragma once
#include <stdint.h>
struct ToneSample {
  uint32_t t;                                                       // micros()
  int16_t i, q;
};

// Caller serializes access. Never overwrite an unread sample.
struct ToneQueue {
  uint32_t head=0,tail=0,lost=0;
  void clear(){tail=head;lost=0;}
  template<unsigned N> void push(ToneSample *ring,const ToneSample &s) {
    if(head-tail>=N) {++lost;return;}
    ring[head++%N]=s;
  }
  template<unsigned N> bool pop(ToneSample *ring,ToneSample &s) {
    if(head==tail) return false;
    s=ring[tail++%N];
    return true;
  }
};
