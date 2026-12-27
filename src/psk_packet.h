#pragma once
#include <stdint.h>
#include <string.h>

// PSK Reporter IPFIX, receiver + sender with locator (pskdev.html).
class SpotPacket {
  uint16_t start;
  void b(uint8_t v) { if(size<sizeof(data)) data[size++]=v; else valid=false; }
  void u16(uint16_t v) { b(v>>8); b(v); }
  void u32(uint32_t v) { u16(v>>16); u16(v); }
  void field(int id,int length=65535) { u16(0x8000|id); u16(length); u32(30351); }
  void str(const char *s) { b(strlen(s)); while(*s) b(*s++); }
  void set(int id) { start=size; u16(id); u16(0); }
  void closeSet() {
    while(valid && size%4) b(0);
    if(valid) { data[start+2]=(size-start)>>8; data[start+3]=size-start; }
  }
 public:
  uint8_t data[1280];
  uint16_t size=0;
  bool valid=true;
  SpotPacket(uint32_t now,uint32_t seq,uint32_t session,const char *call,const char *grid,const char *version) {
    u16(10); u16(0); u32(now); u32(seq); u32(session);
    set(3); u16(0x9992); u16(3); u16(1); field(2); field(4); field(8); closeSet();
    set(2); u16(0x9993); u16(6); field(1); field(5,4); field(10); field(11,1);
    field(3); u16(150); u16(4); closeSet();
    set(0x9992); str(call); str(grid); str(version); closeSet();
    set(0x9993);
  }
  void add(const char *call,uint32_t hz,const char *grid,uint32_t utc,const char *mode="FT8") {
    str(call); u32(hz); str(mode); b(1); str(grid); u32(utc);
  }
  bool finish() {
    closeSet(); data[2]=size>>8; data[3]=size;
    return valid;
  }
};
