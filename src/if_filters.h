#pragma once
#include <stdint.h>
namespace IFSelect {
constexpr uint8_t nfmCount=7;
// Keep NFM EEPROM slots 1..4 and all fourteen AM/SAM IDs unchanged.
inline uint8_t filter(bool nfm,unsigned slot) {
  static const uint8_t map[]={1,2,3,4,12,15,16};
  return nfm ? (slot>=1 && slot<=nfmCount?map[slot-1]:4) : slot;
}
// Shared detector and audio path. Never narrow an already wider IF.
inline uint8_t panorama(uint8_t selected,unsigned selectedHz,unsigned span){
  if(span<=selectedHz)return selected;
  return span<=6000?3:span<=10000?12:14;
}
inline int samOffset(int tenths) {return 50*tenths-700;}
}
