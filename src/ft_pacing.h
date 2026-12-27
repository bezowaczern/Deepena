#pragma once
#include <stdint.h>

namespace ft {
// One command (address + 7 bytes), one read (address + 2 bytes), incl. ACKs.
constexpr unsigned clocksPerRead=9*(8+3);
constexpr unsigned maxReads=400000/clocksPerRead;
struct Pacing {
  uint32_t seed=1;
  uint8_t failures=0, reads=0;
  bool yieldTick(bool ok) {
    if(!ok) {
      if(failures<5) ++failures;
      return true;
    }
    failures=0;
    return (++reads&63)==0;
  }
  unsigned ticks() const { return 1u<<failures; }
  unsigned jitter() {
    seed=1664525u*seed+1013904223u;
    return seed>>26; // preserve irregular sampling to break periodic aliases
  }
};
}
