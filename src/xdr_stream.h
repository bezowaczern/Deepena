#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

namespace Xdr {
// Independent partial lines for serial and network. Discard overlong frames
// through the newline, including any suffix that resembles another command.
struct Input {
  char line[17]={};
  uint8_t used=0;
  bool bad=false;
  void reset() {used=0;bad=false;}
  template<class Stream> bool read(Stream &in) {
    for(int budget=64;budget && in.available()>0;--budget) {
      int c=in.read();
      if(c<0) break;
      if(c=='\r') continue;
      if(c=='\n') {
        line[used]=0;
        bool ready=used && !bad;
        reset();
        if(ready) return true;
      } else if(!c || used==16) bad=true;
      else line[used++]=c;
    }
    return false;
  }
};
inline void status(char (&out)[64],char stereo,int signal,int wam,int usn,int bw) {
  int tenths=signal+108;
  snprintf(out,sizeof(out),"S%c%s%d.%d,%d,%d,%d\n\n",stereo,tenths<0?"-":"",
           abs(tenths)/10,abs(tenths)%10,wam/10,usn/10,bw);
}
}
