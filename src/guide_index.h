#pragma once
#include <stdint.h>
#include <memory>
#include <new>
#include <strings.h>
#include <string.h>

namespace Guide {
inline bool contains(const char *text,const char *key) {
  size_t n=strlen(key);
  if(!n) return true;
  while(*text) if(!strncasecmp(text++,key,n)) return true;
  return false;
}

// The v2 writer appends dictionary strings in ID order, immediately
// after the offsets. Keep a partial string across sequential reads.
struct Dictionary {
  unsigned id=0,used=0;
  char text[64];
  bool any=false;
  template<class Match> void consume(const uint8_t *data,unsigned n,unsigned limit,uint8_t *bits,Match match) {
    for(unsigned j=0;j<n && id<limit;++j) {
      if(data[j]) {
        if(used+1<sizeof(text)) text[used++]=data[j];
      } else {
        text[used]=0;
        if(match(text)) {
          bits[id/8]|=1u<<(id%8);
          any=true;
        }
        ++id;
        used=0;
      }
    }
  }
};

struct Index {
  std::unique_ptr<uint8_t[]> bits;
  uint32_t size=0,total=0;
  bool init(uint32_t n) {
    total=0;
    size=n;
    bits.reset(new(std::nothrow) uint8_t[(n+7)/8]());
    return bool(bits);
  }
  void add(uint32_t row) {
    bits[row/8]|=1u<<(row%8);
    ++total;
  }
  // Skip whole bytes when locating the first row of a page.
  uint32_t locate(uint32_t skip) const {
    for(uint32_t i=0;i<size;i+=8) {
      unsigned mask=bits[i/8],n=__builtin_popcount(mask);
      if(skip<n) {
        while(skip--) mask&=mask-1;
        return i+__builtin_ctz(mask);
      }
      skip-=n;
    }
    return size;
  }
};
}
